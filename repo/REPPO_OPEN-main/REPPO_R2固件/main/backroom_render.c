#include "backroom_render.h"

#include "backroom_font.h"

#include <stdio.h>
#include <string.h>

#define BR_LOGICAL_WIDTH 106
#define BR_LOGICAL_HEIGHT 56
#define BR_SCALE 3
#define BR_MARGIN 1

typedef struct {
    uint32_t bg;
    uint32_t fg;
} br_colors_t;

static const br_colors_t PALETTES[BR_PALETTE_COUNT] = {
    {0x000000, 0xA4A870},
    {0x000000, 0xE3E3DD},
    {0x080700, 0xE7C84D},
    {0x0F0504, 0xE25A4D},
    {0xE3E3DD, 0x1A1A17},
};

static void box(lv_draw_ctx_t *ctx, const lv_area_t *origin, int x, int y,
                int w, int h, uint32_t color)
{
    if (w <= 0 || h <= 0) return;
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = lv_color_hex(color);
    dsc.bg_opa = LV_OPA_COVER;
    lv_area_t area = {
        origin->x1 + BR_MARGIN + x * BR_SCALE,
        origin->y1 + BR_MARGIN + y * BR_SCALE,
        origin->x1 + BR_MARGIN + (x + w) * BR_SCALE - 1,
        origin->y1 + BR_MARGIN + (y + h) * BR_SCALE - 1,
    };
    lv_draw_rect(ctx, &dsc, &area);
}

static uint32_t utf8_next(const char **text)
{
    const unsigned char *p = (const unsigned char *)*text;
    uint32_t cp;
    if (*p < 0x80u) {
        cp = *p++;
    } else if ((*p & 0xE0u) == 0xC0u) {
        cp = (uint32_t)(p[0] & 0x1Fu) << 6;
        cp |= (uint32_t)(p[1] & 0x3Fu);
        p += 2;
    } else if ((*p & 0xF0u) == 0xE0u) {
        cp = (uint32_t)(p[0] & 0x0Fu) << 12;
        cp |= (uint32_t)(p[1] & 0x3Fu) << 6;
        cp |= (uint32_t)(p[2] & 0x3Fu);
        p += 3;
    } else {
        cp = (uint32_t)(p[0] & 0x07u) << 18;
        cp |= (uint32_t)(p[1] & 0x3Fu) << 12;
        cp |= (uint32_t)(p[2] & 0x3Fu) << 6;
        cp |= (uint32_t)(p[3] & 0x3Fu);
        p += 4;
    }
    *text = (const char *)p;
    return cp;
}

static const br_glyph_t *find_glyph(const br_font_t *font, uint32_t codepoint)
{
    uint16_t low = 0;
    uint16_t high = font->count;
    while (low < high) {
        uint16_t mid = (uint16_t)(low + (high - low) / 2u);
        if (font->glyphs[mid].codepoint < codepoint) low = (uint16_t)(mid + 1u);
        else high = mid;
    }
    if (low < font->count && font->glyphs[low].codepoint == codepoint) {
        return &font->glyphs[low];
    }
    return NULL;
}

static int text(lv_draw_ctx_t *ctx, const lv_area_t *origin, int x, int y,
                const char *value, const br_font_t *font, uint32_t color)
{
    if (value == NULL) return x;
    const char *cursor = value;
    while (*cursor) {
        uint32_t cp = utf8_next(&cursor);
        if (cp == '\n') {
            y += font->line_height;
            continue;
        }
        const br_glyph_t *glyph = find_glyph(font, cp);
        if (glyph == NULL) {
            box(ctx, origin, x, y + 1, 5, 1, color);
            box(ctx, origin, x, y + 7, 5, 1, color);
            box(ctx, origin, x, y + 1, 1, 7, color);
            box(ctx, origin, x + 4, y + 1, 1, 7, color);
            x += 6;
            continue;
        }
        const uint8_t *bits = font->bits + glyph->offset;
        uint8_t stride = (uint8_t)((glyph->width + 7u) / 8u);
        int top = y + font->baseline - glyph->top;
        for (uint8_t row = 0; row < glyph->rows; ++row) {
            for (uint8_t col = 0; col < glyph->width; ++col) {
                uint8_t value_byte = bits[row * stride + col / 8u];
                if (value_byte & (uint8_t)(0x80u >> (col & 7u))) {
                    box(ctx, origin, x + glyph->left + col, top + row, 1, 1, color);
                }
            }
        }
        x += glyph->advance;
    }
    return x;
}

static void selection_arrow(lv_draw_ctx_t *ctx, const lv_area_t *origin,
                            int x, int y, uint32_t color)
{
    box(ctx, origin, x, y, 1, 1, color);
    box(ctx, origin, x + 1, y + 1, 1, 1, color);
    box(ctx, origin, x + 2, y + 2, 1, 1, color);
    box(ctx, origin, x + 1, y + 3, 1, 1, color);
    box(ctx, origin, x, y + 4, 1, 1, color);
}

static void option_text(lv_draw_ctx_t *ctx, const lv_area_t *origin,
                        int x, int y, const char *value, bool selected,
                        const br_colors_t *palette)
{
    int end = text(ctx, origin, x, y, value, &br_font_body, palette->fg);
    if (selected) selection_arrow(ctx, origin, end + 2, y, palette->fg);
}

static void text_wrapped(lv_draw_ctx_t *ctx, const lv_area_t *origin, int x, int y,
                         int max_x, int max_lines, const char *value,
                         const br_font_t *font, uint32_t color)
{
    if (value == NULL) return;
    int line = 0;
    int cursor_x = x;
    const char *cursor = value;
    while (*cursor && line < max_lines) {
        uint32_t cp = utf8_next(&cursor);
        if (cp == '\n') {
            cursor_x = x;
            y += font->line_height;
            ++line;
            continue;
        }
        const br_glyph_t *glyph = find_glyph(font, cp);
        int advance = glyph ? glyph->advance : 6;
        if (cursor_x + advance > max_x && cursor_x > x) {
            cursor_x = x;
            y += font->line_height;
            ++line;
            if (line >= max_lines) break;
        }
        char one[5] = {0};
        if (cp < 0x80u) {
            one[0] = (char)cp;
        } else if (cp < 0x800u) {
            one[0] = (char)(0xC0u | (cp >> 6));
            one[1] = (char)(0x80u | (cp & 0x3Fu));
        } else if (cp < 0x10000u) {
            one[0] = (char)(0xE0u | (cp >> 12));
            one[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
            one[2] = (char)(0x80u | (cp & 0x3Fu));
        } else {
            one[0] = (char)(0xF0u | (cp >> 18));
            one[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
            one[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
            one[3] = (char)(0x80u | (cp & 0x3Fu));
        }
        cursor_x = text(ctx, origin, cursor_x, y, one, font, color);
    }
}

static void header(lv_draw_ctx_t *ctx, const lv_area_t *a, const br_game_t *game,
                   const br_ui_t *ui, const br_colors_t *palette)
{
    char status[24];
    box(ctx, a, 0, 0, BR_LOGICAL_WIDTH, 10, palette->fg);
    text(ctx, a, 2, 1, br_ui_title(ui), &br_font_body, palette->bg);
    snprintf(status, sizeof(status), "%05lu", (unsigned long)game->daily_steps);
    text(ctx, a, 74, 2, status, &br_font_body, palette->bg);
}

static void toast(lv_draw_ctx_t *ctx, const lv_area_t *a, const br_ui_t *ui,
                  const br_colors_t *palette)
{
    if (ui->toast_ms == 0u || ui->toast[0] == '\0') return;
    box(ctx, a, 0, 52, BR_LOGICAL_WIDTH, 4, palette->fg);
    text(ctx, a, 2, 45, ui->toast, &br_font_body, palette->fg);
}

static void menu(lv_draw_ctx_t *ctx, const lv_area_t *a, const br_ui_t *ui,
                 const br_colors_t *palette)
{
    uint8_t count = br_ui_menu_count(ui);
    uint8_t start = ui->cursor > 3u ? (uint8_t)(ui->cursor - 3u) : 0u;
    for (uint8_t row = 0; row < 4u && start + row < count; ++row) {
        uint8_t index = (uint8_t)(start + row);
        int y = 11 + row * 9;
        bool selected = index == ui->cursor;
        option_text(ctx, a, 4, y, br_ui_menu_label(ui, index), selected, palette);
    }
}

static void setup_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                         const br_game_t *game, const br_ui_t *ui,
                         const br_colors_t *palette)
{
    char rows[6][32];
    snprintf(rows[0], sizeof(rows[0]), "姓名 %s", game->name);
    snprintf(rows[1], sizeof(rows[1]), "年龄 %u", (unsigned)game->age);
    snprintf(rows[2], sizeof(rows[2]), "生日 %02u-%02u",
             (unsigned)game->birthday_month, (unsigned)game->birthday_day);
    snprintf(rows[3], sizeof(rows[3]), "城市 %s", game->city);
    snprintf(rows[4], sizeof(rows[4]), "兴趣 观察%s记录",
             (game->interests & 0x02u) ? "/修缮/" : "/");
    snprintf(rows[5], sizeof(rows[5]), "完成登记");
    uint8_t start = ui->cursor > 3u ? (uint8_t)(ui->cursor - 3u) : 0u;
    for (uint8_t row = 0; row < 4u && start + row < 6u; ++row) {
        uint8_t index = (uint8_t)(start + row);
        int y = 11 + row * 9;
        bool selected = index == ui->cursor;
        option_text(ctx, a, 4, y, rows[index], selected, palette);
    }
}

static void expedition_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                              const br_game_t *game, const br_colors_t *palette)
{
    char line[32];
    int scroll = (int)(game->route_steps / 110u);
    for (int i = 0; i < 4; ++i) {
        int y = 12 + i * 5;
        box(ctx, a, 8 + i * 5, y, 2, 2, palette->fg);
        box(ctx, a, 98 - i * 5, y, 2, 2, palette->fg);
    }
    box(ctx, a, 48 - scroll % 12, 15, 12, 20, palette->fg);
    box(ctx, a, 50 - scroll % 12, 17, 8, 16, palette->bg);
    box(ctx, a, 46 - scroll % 12, 18, 16, 1, palette->fg);
    box(ctx, a, 46 - scroll % 12, 31, 16, 1, palette->fg);
    box(ctx, a, 6, 34, 94, 1, palette->fg);
    snprintf(line, sizeof(line), "行进 %lu/%u",
             (unsigned long)game->route_steps, BR_ROUTE_TARGET_STEPS);
    text(ctx, a, 3, 38, line, &br_font_body, palette->fg);
    int progress = (int)(game->route_steps * 96u / BR_ROUTE_TARGET_STEPS);
    box(ctx, a, 3, 54, 98, 1, palette->fg);
    box(ctx, a, 4, 54, progress, 1, palette->bg);
}

static void event_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                         const br_game_t *game, const br_ui_t *ui,
                         const br_colors_t *palette)
{
    static const char *const choices[] = {"记录", "绕开", "接触"};
    text(ctx, a, 3, 10, br_event_title(game), &br_font_strong, palette->fg);
    text_wrapped(ctx, a, 3, 21, 103, 2, br_event_body(game),
                 &br_font_body, palette->fg);
    for (uint8_t i = 0; i < 3u; ++i) {
        int x = 3 + i * 34;
        bool selected = ui->cursor == i;
        option_text(ctx, a, x, 46, choices[i], selected, palette);
    }
}

static void status_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                          const br_game_t *game, const br_colors_t *palette)
{
    char line[40];
    snprintf(line, sizeof(line), "饥饿 %u  体力 %u", game->hunger, game->stamina);
    text(ctx, a, 4, 12, line, &br_font_body, palette->fg);
    snprintf(line, sizeof(line), "理智 %u  现金 %lu",
             game->sanity, (unsigned long)game->cash);
    text(ctx, a, 4, 23, line, &br_font_body, palette->fg);
    snprintf(line, sizeof(line), "实体 %u 研究 %u 遗物 %u",
             game->entity_count, game->research_count, game->relic_count);
    text(ctx, a, 4, 34, line, &br_font_body, palette->fg);
}

static void research_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                            const br_game_t *game, const br_colors_t *palette)
{
    for (uint8_t i = 0; i < 4u && i < game->log_count; ++i) {
        text(ctx, a, 3, 11 + i * 10, br_last_log(game, i),
             &br_font_body, palette->fg);
    }
}

static void contacts_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                            const br_game_t *game, const br_colors_t *palette)
{
    if (game->encounter_count == 0u) {
        text(ctx, a, 4, 18, "尚未记录任何玩家", &br_font_body, palette->fg);
        return;
    }
    for (uint8_t i = 0; i < 4u && i < game->encounter_count; ++i) {
        char line[40];
        snprintf(line, sizeof(line), "%s · %s  x%u",
                 game->encounters[i].name, game->encounters[i].city,
                 (unsigned)game->encounters[i].encounters);
        text_wrapped(ctx, a, 3, 11 + i * 9, 103, 1, line,
                     &br_font_body, palette->fg);
    }
}

static void mail_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                        const br_game_t *game, const br_colors_t *palette)
{
    char line[40];
    text(ctx, a, 4, 10, "CH成员通讯密函", &br_font_strong, palette->fg);
    snprintf(line, sizeof(line), "姓名 %s", game->name);
    text(ctx, a, 4, 21, line, &br_font_body, palette->fg);
    snprintf(line, sizeof(line), "城市 %s", game->city);
    text(ctx, a, 4, 30, line, &br_font_body, palette->fg);
    snprintf(line, sizeof(line), "生日 %02u-%02u  年龄 %u",
             game->birthday_month, game->birthday_day, game->age);
    text(ctx, a, 4, 39, line, &br_font_body, palette->fg);
}

static void items_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                         const br_game_t *game, const br_ui_t *ui,
                         const br_colors_t *palette)
{
    char line[28];
    for (uint8_t i = 0; i < BR_ITEM_COUNT; ++i) {
        bool selected = i == ui->cursor;
        int y = 12 + i * 10;
        snprintf(line, sizeof(line), "%s x%u", br_item_name((br_item_t)i),
                 game->inventory[i]);
        option_text(ctx, a, 4, y, line, selected, palette);
    }
}

static void shop_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                        const br_game_t *game, const br_ui_t *ui,
                        const br_colors_t *palette)
{
    char line[24];
    for (uint8_t i = 0; i < BR_ITEM_COUNT; ++i) {
        bool selected = i == ui->cursor;
        int y = 12 + i * 10;
        snprintf(line, sizeof(line), "%s  x%u", br_item_name((br_item_t)i),
                 game->inventory[i]);
        option_text(ctx, a, 4, y, line, selected, palette);
    }
    snprintf(line, sizeof(line), "现金 %lu", (unsigned long)game->cash);
    text(ctx, a, 3, 44, line, &br_font_body, palette->fg);
}

static void social_settings_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                                   const br_game_t *game, const br_ui_t *ui,
                                   const br_colors_t *palette)
{
    char line[32];
    option_text(ctx, a, 3, 12, "擦肩播报", ui->cursor == 0u, palette);
    snprintf(line, sizeof(line), "%s", game->social_enabled ? "已开启" : "已关闭");
    text(ctx, a, 70, 12, line, &br_font_body, palette->fg);
    text(ctx, a, 3, 24, "仅广播昵称与城市", &br_font_body, palette->fg);
    snprintf(line, sizeof(line), "记录 %u/%u", game->encounter_count,
             BR_MAX_ENCOUNTERS);
    text(ctx, a, 3, 34, line, &br_font_body, palette->fg);
    option_text(ctx, a, 3, 43, "清空全部擦肩记录",
                ui->cursor == 1u, palette);
}

static void confirm_screen(lv_draw_ctx_t *ctx, const lv_area_t *a,
                           const br_ui_t *ui, const br_colors_t *palette)
{
    const char *question = "确认执行此操作？";
    if (ui->view == BR_VIEW_CONFIRM_EXIT) {
        question = "确认退出后室日常？";
    } else if (ui->view == BR_VIEW_CONFIRM_SOCIAL) {
        question = "确认更改擦肩广播？";
    } else if (ui->view == BR_VIEW_CONFIRM_CLEAR_ENCOUNTERS) {
        question = "确认清空全部擦肩记录？";
    }
    text_wrapped(ctx, a, 4, 13, 102, 2, question, &br_font_body, palette->fg);
    option_text(ctx, a, 12, 34, "是", ui->cursor == 0u, palette);
    option_text(ctx, a, 12, 45, "否", ui->cursor == 1u, palette);
}

void backroom_render(lv_draw_ctx_t *ctx, const lv_area_t *bounds,
                     const br_game_t *game, const br_ui_t *ui)
{
    const br_colors_t *palette = &PALETTES[game->palette % BR_PALETTE_COUNT];
    box(ctx, bounds, -1, -1, BR_LOGICAL_WIDTH + 2, BR_LOGICAL_HEIGHT + 2,
        palette->bg);
    header(ctx, bounds, game, ui, palette);

    switch (ui->view) {
    case BR_VIEW_SETUP:
        setup_screen(ctx, bounds, game, ui, palette);
        break;
    case BR_VIEW_SAFE:
        menu(ctx, bounds, ui, palette);
        break;
    case BR_VIEW_EXPEDITION:
        expedition_screen(ctx, bounds, game, palette);
        break;
    case BR_VIEW_EVENT:
        event_screen(ctx, bounds, game, ui, palette);
        break;
    case BR_VIEW_SUMMARY:
        text(ctx, bounds, 3, 14, "今日巡检结束", &br_font_strong, palette->fg);
        text(ctx, bounds, 3, 28, "4个事件已归档", &br_font_body, palette->fg);
        break;
    case BR_VIEW_DEAD:
        text(ctx, bounds, 3, 14, "成员已失联", &br_font_strong, palette->fg);
        text(ctx, bounds, 3, 28, "记录已写入失踪列表", &br_font_body, palette->fg);
        break;
    case BR_VIEW_ITEMS:
        items_screen(ctx, bounds, game, ui, palette);
        break;
    case BR_VIEW_SHOP:
        shop_screen(ctx, bounds, game, ui, palette);
        break;
    case BR_VIEW_STATUS:
        status_screen(ctx, bounds, game, palette);
        break;
    case BR_VIEW_CODEX:
        status_screen(ctx, bounds, game, palette);
        break;
    case BR_VIEW_RESEARCH:
        research_screen(ctx, bounds, game, palette);
        break;
    case BR_VIEW_CONTACTS:
    case BR_VIEW_ENCOUNTERS:
        contacts_screen(ctx, bounds, game, palette);
        break;
    case BR_VIEW_MAIL:
        mail_screen(ctx, bounds, game, palette);
        break;
    case BR_VIEW_SOCIAL_SETTINGS:
        social_settings_screen(ctx, bounds, game, ui, palette);
        break;
    case BR_VIEW_CONFIRM_EXIT:
    case BR_VIEW_CONFIRM_SOCIAL:
    case BR_VIEW_CONFIRM_CLEAR_ENCOUNTERS:
        confirm_screen(ctx, bounds, ui, palette);
        break;
    case BR_VIEW_LOADOUT: {
        char line[30];
        text(ctx, bounds, 3, 11, "今日携带三件补给", &br_font_body, palette->fg);
        for (uint8_t i = 0; i < BR_ITEM_COUNT; ++i) {
            snprintf(line, sizeof(line), "%s x%u", br_item_name((br_item_t)i),
                     game->inventory[i]);
            text(ctx, bounds, 3, 21 + i * 8, line, &br_font_body, palette->fg);
        }
        bool selected = ui->cursor == 3u;
        option_text(ctx, bounds, 31, 44, "出发", selected, palette);
        break;
    }
    case BR_VIEW_ENTRY:
        text(ctx, bounds, 3, 13, "维护走廊 / 2000步", &br_font_body, palette->fg);
        text(ctx, bounds, 3, 25, "完成4次事件后自动返回", &br_font_body, palette->fg);
        break;
    case BR_VIEW_EQUIPMENT:
        text(ctx, bounds, 3, 13, "已装备", &br_font_body, palette->fg);
        text(ctx, bounds, 3, 24, "杏仁水 / 面包 / 电池", &br_font_body, palette->fg);
        break;
    case BR_VIEW_DECOR:
        text(ctx, bounds, 3, 13, "房间装修", &br_font_body, palette->fg);
        text(ctx, bounds, 3, 25, "窗外景象跟随真实时间", &br_font_body, palette->fg);
        text(ctx, bounds, 3, 46, "档案未开放", &br_font_body, palette->fg);
        break;
    case BR_VIEW_SETTINGS:
        option_text(ctx, bounds, 3, 11, "画面配色", ui->cursor == 0u, palette);
        option_text(ctx, bounds, 3, 22, "擦肩功能", ui->cursor == 1u, palette);
        text(ctx, bounds, 72, 22, game->social_enabled ? "开" : "关",
             &br_font_body, palette->fg);
        break;
    default:
        menu(ctx, bounds, ui, palette);
        break;
    }

    toast(ctx, bounds, ui, palette);
}
