#include "backroom_ui.h"

#include <stdio.h>
#include <string.h>

static const char *const SAFE_MENU[] = {
    "后室入口", "M.E.G.研究所", "黑市", "物品",
    "装备", "个人状态", "房间装修", "设置与调试", "退出后室日常",
};
static const char *const MEG_MENU[] = {
    "收容所", "实体图鉴", "研究记录", "探险者遗物", "M.E.G.通讯机",
};
static const char *const COMMS_MENU[] = {
    "通讯密函", "通讯录", "擦肩记录", "擦肩设置",
};
static const char *const MARKET_MENU[] = {
    "黑店", "小巷", "苍蝇馆", "跳蚤市场", "酒吧",
};
static const char *const STUB_ONE[] = {"档案未开放"};
static const char *const DEBUG_MENU[] = {
    "开始今日行程", "模拟100步", "模拟500步",
    "模拟擦肩", "清空擦肩记录", "返回游戏目录",
};
static const char *const SHOP_MENU[] = {"杏仁水 12", "面包 8", "电池 10"};
static const char *const ITEM_MENU[] = {"杏仁水", "面包", "电池"};
static const char *const SETTINGS_MENU[] = {
    "画面配色", "擦肩功能",
};
static const char *const SOCIAL_SETTINGS_MENU[] = {
    "擦肩广播", "清空记录",
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static void set_view(br_ui_t *ui, br_view_t view)
{
    ui->view = view;
    ui->cursor = 0;
    ui->scroll = 0;
    ui->dirty = true;
}

void br_ui_notify(br_ui_t *ui, const char *message)
{
    snprintf(ui->toast, sizeof(ui->toast), "%s", message ? message : "");
    ui->toast_ms = 2200u;
    ui->dirty = true;
}

void br_ui_init(br_ui_t *ui, const br_game_t *game)
{
    memset(ui, 0, sizeof(*ui));
    if (game->phase == BR_PHASE_DEAD) ui->view = BR_VIEW_DEAD;
    else if (game->phase == BR_PHASE_EVENT) ui->view = BR_VIEW_EVENT;
    else if (game->phase == BR_PHASE_SUMMARY) ui->view = BR_VIEW_SUMMARY;
    else if (game->phase == BR_PHASE_EXPEDITION) ui->view = BR_VIEW_EXPEDITION;
    else if (!game->setup_complete) ui->view = BR_VIEW_SETUP;
    else ui->view = BR_VIEW_SAFE;
    ui->dirty = true;
}

uint8_t br_ui_menu_count(const br_ui_t *ui)
{
    switch (ui->view) {
    case BR_VIEW_SAFE: return (uint8_t)COUNT(SAFE_MENU);
    case BR_VIEW_MEG: return (uint8_t)COUNT(MEG_MENU);
    case BR_VIEW_COMMS: return (uint8_t)COUNT(COMMS_MENU);
    case BR_VIEW_MARKET: return (uint8_t)COUNT(MARKET_MENU);
    case BR_VIEW_CONTAINMENT:
    case BR_VIEW_RELICS:
    case BR_VIEW_ALLEY:
    case BR_VIEW_DINER:
    case BR_VIEW_FLEA:
    case BR_VIEW_BAR:
    case BR_VIEW_DECOR:
        return (uint8_t)COUNT(STUB_ONE);
    case BR_VIEW_DEBUG: return (uint8_t)COUNT(DEBUG_MENU);
    case BR_VIEW_SHOP: return (uint8_t)COUNT(SHOP_MENU);
    case BR_VIEW_ITEMS: return (uint8_t)COUNT(ITEM_MENU);
    case BR_VIEW_SETTINGS: return (uint8_t)COUNT(SETTINGS_MENU);
    case BR_VIEW_SOCIAL_SETTINGS: return 2;
    case BR_VIEW_SETUP: return 6;
    case BR_VIEW_LOADOUT: return 4;
    case BR_VIEW_EXPEDITION: return 1;
    case BR_VIEW_EVENT: return 3;
    case BR_VIEW_CONFIRM_EXIT:
    case BR_VIEW_CONFIRM_SOCIAL:
    case BR_VIEW_CONFIRM_CLEAR_ENCOUNTERS:
        return 2;
    case BR_VIEW_SUMMARY:
    case BR_VIEW_DEAD: return 1;
    case BR_VIEW_MAIL: return 2;
    case BR_VIEW_CONTACTS:
    case BR_VIEW_ENCOUNTERS: return 1;
    default: return 0;
    }
}

const char *br_ui_menu_label(const br_ui_t *ui, uint8_t index)
{
    switch (ui->view) {
    case BR_VIEW_SAFE: return index < COUNT(SAFE_MENU) ? SAFE_MENU[index] : "";
    case BR_VIEW_MEG: return index < COUNT(MEG_MENU) ? MEG_MENU[index] : "";
    case BR_VIEW_COMMS: return index < COUNT(COMMS_MENU) ? COMMS_MENU[index] : "";
    case BR_VIEW_MARKET: return index < COUNT(MARKET_MENU) ? MARKET_MENU[index] : "";
    case BR_VIEW_DEBUG: return index < COUNT(DEBUG_MENU) ? DEBUG_MENU[index] : "";
    case BR_VIEW_SHOP: return index < COUNT(SHOP_MENU) ? SHOP_MENU[index] : "";
    case BR_VIEW_ITEMS: return index < COUNT(ITEM_MENU) ? ITEM_MENU[index] : "";
    case BR_VIEW_SETTINGS: return index < COUNT(SETTINGS_MENU) ? SETTINGS_MENU[index] : "";
    case BR_VIEW_SOCIAL_SETTINGS:
        return index < COUNT(SOCIAL_SETTINGS_MENU) ? SOCIAL_SETTINGS_MENU[index] : "";
    default: return STUB_ONE[0];
    }
}

const char *br_ui_title(const br_ui_t *ui)
{
    switch (ui->view) {
    case BR_VIEW_SETUP: return "CH成员登记";
    case BR_VIEW_SAFE: return "安全区";
    case BR_VIEW_ENTRY: return "后室入口";
    case BR_VIEW_LOADOUT: return "携带补给";
    case BR_VIEW_EXPEDITION: return "维护走廊";
    case BR_VIEW_EVENT: return "异常事件";
    case BR_VIEW_SUMMARY: return "巡检完成";
    case BR_VIEW_DEAD: return "成员失联";
    case BR_VIEW_MEG: return "M.E.G.研究所";
    case BR_VIEW_CONTAINMENT: return "收容所";
    case BR_VIEW_CODEX: return "实体图鉴";
    case BR_VIEW_RESEARCH: return "研究记录";
    case BR_VIEW_RELICS: return "探险者遗物";
    case BR_VIEW_COMMS: return "M.E.G.通讯机";
    case BR_VIEW_MAIL: return "通讯密函";
    case BR_VIEW_CONTACTS: return "通讯录";
    case BR_VIEW_ENCOUNTERS: return "擦肩记录";
    case BR_VIEW_SOCIAL_SETTINGS: return "擦肩设置";
    case BR_VIEW_MARKET: return "黑市";
    case BR_VIEW_SHOP: return "黑店";
    case BR_VIEW_ALLEY: return "小巷";
    case BR_VIEW_DINER: return "苍蝇馆";
    case BR_VIEW_FLEA: return "跳蚤市场";
    case BR_VIEW_BAR: return "酒吧";
    case BR_VIEW_ITEMS: return "物品";
    case BR_VIEW_EQUIPMENT: return "装备";
    case BR_VIEW_STATUS: return "成员状态";
    case BR_VIEW_DECOR: return "房间装修";
    case BR_VIEW_SETTINGS: return "设置";
    case BR_VIEW_DEBUG: return "原型调试";
    case BR_VIEW_CONFIRM_EXIT: return "退出后室日常";
    case BR_VIEW_CONFIRM_SOCIAL: return "擦肩广播";
    case BR_VIEW_CONFIRM_CLEAR_ENCOUNTERS: return "清空擦肩记录";
    default: return "Life in the Backrooms";
    }
}

static void setup_cycle(br_game_t *game, uint8_t field, int delta)
{
    static const char *const names[] = {"调查员", "守夜人", "失物招领", "CH-07"};
    static const char *const cities[] = {"未登记", "上海", "北京", "广州", "深圳"};
    int current = 0;
    int count = 1;
    if (field == 0) {
        count = (int)COUNT(names);
        for (int i = 0; i < count; ++i) if (!strcmp(game->name, names[i])) current = i;
        current = (current + delta + count) % count;
        br_set_identity(game, names[current], game->city, game->age,
                        game->birthday_month, game->birthday_day);
    } else if (field == 1) {
        int age = (int)game->age + delta;
        if (age < 16) age = 16;
        if (age > 80) age = 80;
        br_set_identity(game, game->name, game->city, (uint8_t)age,
                        game->birthday_month, game->birthday_day);
    } else if (field == 2) {
        int day = (int)game->birthday_day + delta;
        int month = game->birthday_month;
        if (day < 1) { day = 28; month = month == 1 ? 12 : month - 1; }
        if (day > 28) { day = 1; month = month == 12 ? 1 : month + 1; }
        br_set_identity(game, game->name, game->city, game->age,
                        (uint8_t)month, (uint8_t)day);
    } else if (field == 3) {
        count = (int)COUNT(cities);
        for (int i = 0; i < count; ++i) if (!strcmp(game->city, cities[i])) current = i;
        current = (current + delta + count) % count;
        br_set_identity(game, game->name, cities[current], game->age,
                        game->birthday_month, game->birthday_day);
    } else if (field == 4) {
        game->interests ^= (uint8_t)(1u << ((delta > 0 ? game->interests : 0) % 4u));
        if (game->interests == 0u) game->interests = 1u;
    }
    (void)current;
}

void br_ui_turn(br_ui_t *ui, br_game_t *game, int delta)
{
    if (delta == 0) return;
    if (ui->view == BR_VIEW_SETUP) {
        if (ui->cursor >= 5u) {
            ui->cursor = 0;
            return;
        }
        setup_cycle(game, ui->cursor, delta);
        ui->dirty = true;
        return;
    }
    if (ui->view == BR_VIEW_SETTINGS && ui->cursor == 0u) {
        game->palette = (uint8_t)((game->palette + (delta > 0 ? 1 : BR_PALETTE_COUNT - 1)) %
                                  BR_PALETTE_COUNT);
        ui->dirty = true;
        return;
    }
    uint8_t count = br_ui_menu_count(ui);
    if (count == 0u) return;
    int next = (int)ui->cursor + delta;
    if (next < 0) next = count - 1;
    if (next >= count) next = 0;
    ui->cursor = (uint8_t)next;
    ui->dirty = true;
}

static void enter_parent(br_ui_t *ui)
{
    switch (ui->view) {
    case BR_VIEW_MEG:
    case BR_VIEW_MARKET:
    case BR_VIEW_ITEMS:
    case BR_VIEW_EQUIPMENT:
    case BR_VIEW_STATUS:
    case BR_VIEW_DECOR:
    case BR_VIEW_SETTINGS:
    case BR_VIEW_DEBUG:
        set_view(ui, BR_VIEW_SAFE);
        break;
    case BR_VIEW_CONFIRM_EXIT:
    case BR_VIEW_CONFIRM_SOCIAL:
    case BR_VIEW_CONFIRM_CLEAR_ENCOUNTERS:
        set_view(ui, ui->confirm_parent);
        break;
    case BR_VIEW_CONTAINMENT:
    case BR_VIEW_CODEX:
    case BR_VIEW_RESEARCH:
    case BR_VIEW_RELICS:
    case BR_VIEW_COMMS:
        set_view(ui, BR_VIEW_MEG);
        break;
    case BR_VIEW_MAIL:
    case BR_VIEW_CONTACTS:
    case BR_VIEW_ENCOUNTERS:
    case BR_VIEW_SOCIAL_SETTINGS:
        set_view(ui, BR_VIEW_COMMS);
        break;
    case BR_VIEW_SHOP:
    case BR_VIEW_ALLEY:
    case BR_VIEW_DINER:
    case BR_VIEW_FLEA:
    case BR_VIEW_BAR:
        set_view(ui, BR_VIEW_MARKET);
        break;
    case BR_VIEW_ENTRY:
    case BR_VIEW_LOADOUT:
        set_view(ui, BR_VIEW_SAFE);
        break;
    default:
        break;
    }
}

void br_ui_back(br_ui_t *ui, br_game_t *game)
{
    (void)game;
    if (ui->view == BR_VIEW_SAFE || ui->view == BR_VIEW_SETUP) {
        ui->exit_to_game_menu = true;
        return;
    }
    enter_parent(ui);
}

static void open_view(br_ui_t *ui, br_view_t view)
{
    set_view(ui, view);
}

bool br_ui_click(br_ui_t *ui, br_game_t *game)
{
    if (ui->view == BR_VIEW_CONFIRM_EXIT ||
        ui->view == BR_VIEW_CONFIRM_SOCIAL ||
        ui->view == BR_VIEW_CONFIRM_CLEAR_ENCOUNTERS) {
        if (ui->cursor == 1u) {
            set_view(ui, ui->confirm_parent);
            return true;
        }
        if (ui->view == BR_VIEW_CONFIRM_EXIT) {
            ui->exit_to_game_menu = true;
        } else if (ui->view == BR_VIEW_CONFIRM_SOCIAL) {
            br_set_social_enabled(game, !game->social_enabled);
            br_ui_notify(ui, game->social_enabled ? "擦肩广播已开启" : "擦肩广播已关闭");
            set_view(ui, ui->confirm_parent);
        } else {
            br_clear_encounters(game);
            br_ui_notify(ui, "擦肩记录已清空");
            set_view(ui, ui->confirm_parent);
        }
        return true;
    }

    if (ui->view == BR_VIEW_SETUP) {
        if (ui->cursor < 5u) {
            ui->cursor++;
            ui->dirty = true;
        } else {
            br_complete_setup(game);
            set_view(ui, BR_VIEW_SAFE);
        }
        return false;
    }

    if (ui->view == BR_VIEW_SAFE) {
        switch (ui->cursor) {
        case 0: open_view(ui, BR_VIEW_ENTRY); break;
        case 1: open_view(ui, BR_VIEW_MEG); break;
        case 2: open_view(ui, BR_VIEW_MARKET); break;
        case 3: open_view(ui, BR_VIEW_ITEMS); break;
        case 4: open_view(ui, BR_VIEW_EQUIPMENT); break;
        case 5: open_view(ui, BR_VIEW_STATUS); break;
        case 6: open_view(ui, BR_VIEW_DECOR); break;
        case 7: open_view(ui, BR_VIEW_SETTINGS); break;
        case 8:
            ui->confirm_parent = BR_VIEW_SAFE;
            open_view(ui, BR_VIEW_CONFIRM_EXIT);
            ui->cursor = 1u;
            break;
        default: break;
        }
        return true;
    }

    if (ui->view == BR_VIEW_ENTRY) {
        if (game->phase == BR_PHASE_EXPEDITION) {
            open_view(ui, BR_VIEW_EXPEDITION);
        } else if (game->phase == BR_PHASE_EVENT) {
            open_view(ui, BR_VIEW_EVENT);
        } else if (game->phase == BR_PHASE_SUMMARY) {
            open_view(ui, BR_VIEW_SUMMARY);
        } else {
            open_view(ui, BR_VIEW_LOADOUT);
        }
        return true;
    }

    if (ui->view == BR_VIEW_LOADOUT) {
        if (ui->cursor < 3u) {
            br_item_t item = (br_item_t)ui->cursor;
            if (game->inventory[item] > 0u) {
                game->equipped[game->equipped_count < 3u ? game->equipped_count : 2u] = (uint8_t)item;
                if (game->equipped_count < 3u) ++game->equipped_count;
                br_ui_notify(ui, "已调整携带补给");
            }
        } else if (br_start_expedition(game, game->last_seen_epoch_day)) {
            open_view(ui, BR_VIEW_EXPEDITION);
        } else {
            br_ui_notify(ui, "今日已经完成或行程尚未结束");
        }
        return true;
    }

    if (ui->view == BR_VIEW_EXPEDITION && game->phase == BR_PHASE_EXPEDITION) {
        set_view(ui, BR_VIEW_SAFE);
        return true;
    }

    if (ui->view == BR_VIEW_EVENT) {
        br_event_choice_t choice = (br_event_choice_t)(ui->cursor + 1u);
        if (br_resolve_event(game, choice)) {
            set_view(ui, game->phase == BR_PHASE_DEAD ? BR_VIEW_DEAD :
                        game->phase == BR_PHASE_SUMMARY ? BR_VIEW_SUMMARY :
                        game->phase == BR_PHASE_EVENT ? BR_VIEW_EVENT :
                        BR_VIEW_EXPEDITION);
        }
        return true;
    }

    if (ui->view == BR_VIEW_SUMMARY) {
        br_return_to_safe(game);
        set_view(ui, BR_VIEW_SAFE);
        return true;
    }
    if (ui->view == BR_VIEW_DEAD) {
        br_respawn(game);
        set_view(ui, BR_VIEW_SAFE);
        return true;
    }

    if (ui->view == BR_VIEW_MEG) {
        if (ui->cursor == 0) open_view(ui, BR_VIEW_CONTAINMENT);
        else if (ui->cursor == 1) open_view(ui, BR_VIEW_CODEX);
        else if (ui->cursor == 2) open_view(ui, BR_VIEW_RESEARCH);
        else if (ui->cursor == 3) open_view(ui, BR_VIEW_RELICS);
        else open_view(ui, BR_VIEW_COMMS);
        return true;
    }

    if (ui->view == BR_VIEW_COMMS) {
        if (ui->cursor == 0) open_view(ui, BR_VIEW_MAIL);
        else if (ui->cursor == 1) open_view(ui, BR_VIEW_CONTACTS);
        else if (ui->cursor == 2) open_view(ui, BR_VIEW_ENCOUNTERS);
        else open_view(ui, BR_VIEW_SOCIAL_SETTINGS);
        return true;
    }

    if (ui->view == BR_VIEW_MARKET) {
        static const br_view_t destinations[] = {
            BR_VIEW_SHOP, BR_VIEW_ALLEY, BR_VIEW_DINER, BR_VIEW_FLEA, BR_VIEW_BAR,
        };
        open_view(ui, destinations[ui->cursor % COUNT(destinations)]);
        return true;
    }

    if (ui->view == BR_VIEW_SHOP) {
        br_item_t item = (br_item_t)ui->cursor;
        br_ui_notify(ui, br_buy_item(game, item) ? "交易完成" : "现金不足");
        return true;
    }

    if (ui->view == BR_VIEW_ITEMS) {
        br_item_t item = (br_item_t)ui->cursor;
        br_ui_notify(ui, br_use_item(game, item) ? "补给已使用" : "补给不足");
        return true;
    }

    if (ui->view == BR_VIEW_SOCIAL_SETTINGS) {
        if (ui->cursor == 0) {
            ui->confirm_parent = BR_VIEW_SOCIAL_SETTINGS;
            open_view(ui, BR_VIEW_CONFIRM_SOCIAL);
            ui->cursor = 1u;
        } else if (ui->cursor == 1) {
            ui->confirm_parent = BR_VIEW_SOCIAL_SETTINGS;
            open_view(ui, BR_VIEW_CONFIRM_CLEAR_ENCOUNTERS);
            ui->cursor = 1u;
        }
        return true;
    }

    if (ui->view == BR_VIEW_SETTINGS) {
        if (ui->cursor == 1) {
            ui->confirm_parent = BR_VIEW_SETTINGS;
            open_view(ui, BR_VIEW_CONFIRM_SOCIAL);
            ui->cursor = 1u;
        } else {
            game->palette = (uint8_t)((game->palette + 1u) % BR_PALETTE_COUNT);
            ui->dirty = true;
        }
        return true;
    }

    if (ui->view == BR_VIEW_DEBUG) {
        if (ui->cursor == 0) {
            bool ok = br_start_expedition(game, game->last_seen_epoch_day);
            br_ui_notify(ui, ok ? "今日行程已经开始" : "今日行程不可重复开始");
        } else if (ui->cursor == 1 || ui->cursor == 2) {
            uint32_t result = br_add_steps(game, ui->cursor == 1 ? 100u : 500u,
                                           game->last_seen_epoch_day);
            if (result & BR_STEP_RESULT_EVENT) open_view(ui, BR_VIEW_EVENT);
            else if (result & BR_STEP_RESULT_SUMMARY) open_view(ui, BR_VIEW_SUMMARY);
            else if (result & BR_STEP_RESULT_DEAD) open_view(ui, BR_VIEW_DEAD);
            else br_ui_notify(ui, "步数已记录");
        } else if (ui->cursor == 3) {
            bool ok = br_record_encounter(game, 0xC0DE0001u, "拾荒者", "杭州");
            br_ui_notify(ui, ok ? "模拟擦肩已记录" : "请先开启擦肩广播");
        } else if (ui->cursor == 4) {
            br_clear_encounters(game);
            br_ui_notify(ui, "通讯录已清空");
        } else {
            ui->exit_to_game_menu = true;
        }
        return true;
    }

    if (ui->view == BR_VIEW_EQUIPMENT || ui->view == BR_VIEW_STATUS ||
        ui->view == BR_VIEW_DECOR || ui->view == BR_VIEW_CODEX ||
        ui->view == BR_VIEW_RESEARCH || ui->view == BR_VIEW_MAIL ||
        ui->view == BR_VIEW_CONTACTS || ui->view == BR_VIEW_ENCOUNTERS ||
        ui->view == BR_VIEW_CONTAINMENT || ui->view == BR_VIEW_RELICS ||
        ui->view == BR_VIEW_ALLEY || ui->view == BR_VIEW_DINER ||
        ui->view == BR_VIEW_FLEA || ui->view == BR_VIEW_BAR) {
        enter_parent(ui);
        return true;
    }

    return true;
}

void br_ui_tick(br_ui_t *ui, br_game_t *game, uint32_t elapsed_ms)
{
    (void)game;
    if (ui->toast_ms > elapsed_ms) ui->toast_ms = (uint16_t)(ui->toast_ms - elapsed_ms);
    else ui->toast_ms = 0;
    if (game->phase == BR_PHASE_EVENT && ui->view == BR_VIEW_EXPEDITION) {
        set_view(ui, BR_VIEW_EVENT);
    } else if (game->phase == BR_PHASE_SUMMARY && ui->view == BR_VIEW_EXPEDITION) {
        set_view(ui, BR_VIEW_SUMMARY);
    } else if (game->phase == BR_PHASE_DEAD && ui->view != BR_VIEW_DEAD) {
        set_view(ui, BR_VIEW_DEAD);
    }
}

bool br_ui_take_exit(br_ui_t *ui)
{
    bool exit = ui->exit_to_game_menu;
    ui->exit_to_game_menu = false;
    return exit;
}
