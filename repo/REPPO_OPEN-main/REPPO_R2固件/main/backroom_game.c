#include "backroom_game.h"

#include <stdio.h>
#include <string.h>

#define BR_MAGIC 0x42524D31u
#define BR_SAVE_VERSION 1u

static uint32_t br_rand(br_game_t *game)
{
    uint32_t x = game->rng ? game->rng : 0x6d2b79f5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    game->rng = x;
    return x;
}

static uint8_t br_clamp_u8(int value)
{
    if (value < 0) return 0;
    if (value > 100) return 100;
    return (uint8_t)value;
}

static void br_copy(char *dst, size_t capacity, const char *src)
{
    if (capacity == 0) return;
    if (src == NULL) src = "";
    size_t read = 0;
    size_t write = 0;
    while (src[read] != '\0') {
        unsigned char lead = (unsigned char)src[read];
        size_t length = lead < 0x80u ? 1u :
                        (lead & 0xE0u) == 0xC0u ? 2u :
                        (lead & 0xF0u) == 0xE0u ? 3u : 4u;
        if (write + length + 1u > capacity) break;
        for (size_t i = 0; i < length; ++i) {
            if (src[read + i] == '\0') {
                length = i;
                break;
            }
            dst[write + i] = src[read + i];
        }
        write += length;
        read += length;
    }
    dst[write] = '\0';
}

static void br_log(br_game_t *game, const char *text)
{
    uint8_t index = (uint8_t)((game->log_head + game->log_count) % BR_MAX_LOGS);
    br_copy(game->logs[index], sizeof(game->logs[index]), text);
    if (game->log_count < BR_MAX_LOGS) {
        ++game->log_count;
    } else {
        game->log_head = (uint8_t)((game->log_head + 1u) % BR_MAX_LOGS);
    }
}

static void br_reset_route(br_game_t *game)
{
    game->phase = BR_PHASE_SAFE;
    game->route_steps = 0;
    game->queued_steps = 0;
    game->events_seen = 0;
    game->event_kind = BR_EVENT_NONE;
    game->event_ordinal = 0;
    game->event_choice = BR_EVENT_CHOICE_NONE;
}

static void br_die(br_game_t *game, const char *reason)
{
    game->phase = BR_PHASE_DEAD;
    game->queued_steps = 0;
    game->stamina = 0;
    if (game->death_count < 255u) ++game->death_count;
    br_log(game, reason);
}

static void br_drain_for_steps(br_game_t *game, uint32_t steps)
{
    while (steps > 0 && game->phase == BR_PHASE_EXPEDITION) {
        uint32_t until_hunger = 100u - (game->route_steps % 100u);
        if (until_hunger == 0) until_hunger = 100;
        uint32_t block = steps < until_hunger ? steps : until_hunger;
        steps -= block;
        if (game->hunger > 0u) {
            uint8_t loss = game->hunger < 50u ? 2u : 1u;
            game->hunger = game->hunger > loss ? (uint8_t)(game->hunger - loss) : 0u;
        } else if (game->stamina > 0u) {
            game->stamina = game->stamina > 1u ? (uint8_t)(game->stamina - 1u) : 0u;
            if (game->stamina == 0u) {
                br_die(game, "体力耗尽，已登记为失踪成员");
                return;
            }
        }
    }
}

static bool br_event_disrupts(uint8_t kind)
{
    return kind == BR_EVENT_ANOMALY || kind == BR_EVENT_ENTITY ||
           kind == BR_EVENT_CACHE;
}

static uint8_t br_pick_event(br_game_t *game, uint8_t ordinal)
{
    if (ordinal == 1u) return BR_EVENT_LOOT;
    if (ordinal == 4u) return BR_EVENT_CACHE;

    uint32_t roll = br_rand(game) % 100u;
    if (game->sanity >= 80u) return roll < 70u ? BR_EVENT_TRACE : BR_EVENT_ENTITY;
    if (game->sanity >= 50u)
        return roll < 50u ? BR_EVENT_LOOT : BR_EVENT_ANOMALY;
    if (game->sanity >= 20u)
        return roll < 40u ? BR_EVENT_TRACE : BR_EVENT_ENTITY;
    return roll < 20u ? BR_EVENT_LOOT : BR_EVENT_ANOMALY;
}

static void br_auto_resolve(br_game_t *game, uint8_t kind)
{
    if (kind == BR_EVENT_LOOT) {
        if (game->inventory[BR_ITEM_ALMOND] < 99u) ++game->inventory[BR_ITEM_ALMOND];
        br_log(game, "拾取半瓶杏仁水");
    } else {
        if (game->research_count < 255u) ++game->research_count;
        if (game->sanity < 100u) ++game->sanity;
        br_log(game, "拾取一页维护记录");
    }
}

static void br_trigger_event(br_game_t *game, uint8_t ordinal)
{
    uint8_t kind = br_pick_event(game, ordinal);
    game->event_kind = kind;
    game->event_ordinal = ordinal;
    game->event_choice = BR_EVENT_CHOICE_NONE;
    if (br_event_disrupts(kind)) {
        game->phase = BR_PHASE_EVENT;
    } else {
        br_auto_resolve(game, kind);
        game->event_kind = BR_EVENT_NONE;
    }
}

void br_game_init(br_game_t *game, uint32_t seed)
{
    memset(game, 0, sizeof(*game));
    game->magic = BR_MAGIC;
    game->version = BR_SAVE_VERSION;
    game->hunger = 82u;
    game->stamina = 92u;
    game->sanity = 76u;
    game->cash = 48u;
    game->age = 24u;
    game->palette = BR_PALETTE_OLIVE;
    game->inventory[BR_ITEM_ALMOND] = 2u;
    game->inventory[BR_ITEM_BREAD] = 2u;
    game->inventory[BR_ITEM_BATTERY] = 2u;
    game->equipped[0] = BR_ITEM_ALMOND;
    game->equipped[1] = BR_ITEM_BREAD;
    game->equipped[2] = BR_ITEM_BATTERY;
    game->equipped_count = 3u;
    game->self_social_id = seed ? seed : 0xB4C00001u;
    game->rng = seed ? seed : 0x6d2b79f5u;
    br_copy(game->name, sizeof(game->name), "调查员");
    br_copy(game->city, sizeof(game->city), "未登记");
    game->interests = 0x01u;
    game->birthday_month = 1u;
    game->birthday_day = 1u;
    br_log(game, "CH设备完成自检");
}

void br_set_epoch_day(br_game_t *game, uint32_t epoch_day)
{
    if (game->last_seen_epoch_day != epoch_day) {
        game->daily_steps = 0;
        game->last_seen_epoch_day = epoch_day;
    }
}

void br_set_identity(br_game_t *game, const char *name, const char *city,
                     uint8_t age, uint8_t birthday_month, uint8_t birthday_day)
{
    br_copy(game->name, sizeof(game->name), name);
    br_copy(game->city, sizeof(game->city), city);
    game->age = age > 120u ? 120u : age;
    game->birthday_month = birthday_month >= 1u && birthday_month <= 12u
                               ? birthday_month
                               : 1u;
    game->birthday_day = birthday_day >= 1u && birthday_day <= 31u
                             ? birthday_day
                             : 1u;
}

void br_complete_setup(br_game_t *game)
{
    game->setup_complete = 1u;
    br_log(game, "身份密函已写入设备");
}

bool br_can_start(const br_game_t *game, uint32_t epoch_day)
{
    return game->phase == BR_PHASE_SAFE &&
           game->last_complete_epoch_day != epoch_day;
}

bool br_start_expedition(br_game_t *game, uint32_t epoch_day)
{
    if (!br_can_start(game, epoch_day)) return false;
    br_set_epoch_day(game, epoch_day);
    br_reset_route(game);
    game->phase = BR_PHASE_EXPEDITION;
    game->route_started_epoch_day = epoch_day;
    br_log(game, "进入维护走廊，开始计步");
    return true;
}

uint32_t br_process_pending(br_game_t *game)
{
    uint32_t result = 0;
    while (game->phase == BR_PHASE_EXPEDITION && game->queued_steps > 0u) {
        uint32_t next_threshold = (uint32_t)(game->events_seen + 1u) * BR_EVENT_STEP;
        uint32_t until_event = next_threshold > game->route_steps
                                   ? next_threshold - game->route_steps
                                   : 0u;
        uint32_t route_until_target =
            BR_ROUTE_TARGET_STEPS > game->route_steps
                ? BR_ROUTE_TARGET_STEPS - game->route_steps
                : 0u;
        if (route_until_target == 0u) break;
        uint32_t chunk = game->queued_steps;
        if (until_event > 0u && chunk > until_event) chunk = until_event;
        if (chunk > route_until_target) chunk = route_until_target;
        br_drain_for_steps(game, chunk);
        if (game->phase == BR_PHASE_DEAD) {
            result |= BR_STEP_RESULT_DEAD | BR_STEP_RESULT_STATE_CHANGED;
            break;
        }
        game->route_steps += chunk;
        game->queued_steps -= chunk;
        result |= BR_STEP_RESULT_STATE_CHANGED;
        if (game->route_steps >= next_threshold && game->events_seen < BR_EVENT_COUNT) {
            ++game->events_seen;
            br_trigger_event(game, game->events_seen);
            if (game->phase == BR_PHASE_EVENT) {
                result |= BR_STEP_RESULT_EVENT;
                break;
            }
            if (game->events_seen >= BR_EVENT_COUNT) {
                game->phase = BR_PHASE_SUMMARY;
                game->last_complete_epoch_day = game->route_started_epoch_day;
                br_log(game, "每日巡检完成，自动返回安全区");
                result |= BR_STEP_RESULT_SUMMARY;
                break;
            }
        }
    }
    return result;
}

uint32_t br_add_steps(br_game_t *game, uint32_t steps, uint32_t epoch_day)
{
    uint32_t result = 0;
    br_set_epoch_day(game, epoch_day);
    game->total_steps += steps;
    game->daily_steps += steps;
    if (game->phase == BR_PHASE_EXPEDITION) {
        game->queued_steps += steps;
        result |= br_process_pending(game);
    }
    return result | BR_STEP_RESULT_STATE_CHANGED;
}

static void br_complete_event(br_game_t *game)
{
    game->event_kind = BR_EVENT_NONE;
    if (game->events_seen >= BR_EVENT_COUNT) {
        game->phase = BR_PHASE_SUMMARY;
        game->last_complete_epoch_day = game->route_started_epoch_day;
        br_log(game, "每日巡检完成，自动返回安全区");
    } else {
        game->phase = BR_PHASE_EXPEDITION;
        (void)br_process_pending(game);
    }
}

bool br_resolve_event(br_game_t *game, br_event_choice_t choice)
{
    if (game->phase != BR_PHASE_EVENT) return false;
    game->event_choice = (uint8_t)choice;
    switch (game->event_kind) {
    case BR_EVENT_ANOMALY:
        if (choice == BR_EVENT_CHOICE_OBSERVE) {
            game->sanity = br_clamp_u8((int)game->sanity - 4);
            if (game->research_count < 255u) ++game->research_count;
            br_log(game, "记录门牌数量异常");
        } else if (choice == BR_EVENT_CHOICE_CONTACT) {
            game->sanity = br_clamp_u8((int)game->sanity - 8);
            game->stamina = br_clamp_u8((int)game->stamina - 5);
            if (game->relic_count < 255u) ++game->relic_count;
            br_log(game, "从异常门缝取得样片");
        } else {
            br_log(game, "绕开异常门，路线继续");
        }
        break;
    case BR_EVENT_ENTITY:
        if (choice == BR_EVENT_CHOICE_OBSERVE) {
            game->sanity = br_clamp_u8((int)game->sanity - 8);
            if (game->entity_count < 255u) ++game->entity_count;
            br_log(game, "实体图鉴新增无面员工");
        } else if (choice == BR_EVENT_CHOICE_CONTACT) {
            game->sanity = br_clamp_u8((int)game->sanity - 10);
            game->stamina = br_clamp_u8((int)game->stamina - 18);
            if (game->entity_count < 255u) ++game->entity_count;
            br_log(game, "强制接触实体，体力受损");
            if (game->stamina == 0u) {
                br_die(game, "实体袭击，已登记为失踪成员");
                return true;
            }
        } else {
            game->stamina = br_clamp_u8((int)game->stamina - 4);
            br_log(game, "保持距离，绕开无面员工");
        }
        break;
    case BR_EVENT_CACHE:
        if (choice == BR_EVENT_CHOICE_OBSERVE) {
            game->cash += 20u;
            if (game->relic_count < 255u) ++game->relic_count;
            br_log(game, "打开CH补给箱并取走档案");
        } else if (choice == BR_EVENT_CHOICE_CONTACT) {
            game->cash += 32u;
            game->sanity = br_clamp_u8((int)game->sanity - 6);
            if (game->relic_count < 255u) ++game->relic_count;
            br_log(game, "取走全部缓存，终端出现干扰");
        } else {
            br_log(game, "封存补给箱，未改变现场");
        }
        break;
    default:
        break;
    }
    br_complete_event(game);
    return true;
}

void br_return_to_safe(br_game_t *game)
{
    if (game->phase == BR_PHASE_SUMMARY) {
        br_reset_route(game);
    }
}

void br_respawn(br_game_t *game)
{
    if (game->phase != BR_PHASE_DEAD) return;
    uint8_t deaths = game->death_count;
    uint8_t research = game->research_count;
    uint8_t entities = game->entity_count;
    uint8_t relics = game->relic_count;
    uint8_t palette = game->palette;
    uint8_t social_enabled = game->social_enabled;
    uint8_t encounter_count = game->encounter_count;
    br_encounter_t encounters[BR_MAX_ENCOUNTERS];
    memcpy(encounters, game->encounters, sizeof(encounters));
    char name[BR_NAME_LEN];
    char city[BR_CITY_LEN];
    br_copy(name, sizeof(name), game->name);
    br_copy(city, sizeof(city), game->city);
    uint8_t age = game->age;
    uint8_t month = game->birthday_month;
    uint8_t day = game->birthday_day;
    uint8_t interests = game->interests;
    uint32_t seed = game->rng ^ 0x9E3779B9u;
    uint32_t total_steps = game->total_steps;
    uint32_t epoch_day = game->last_seen_epoch_day;
    uint32_t last_complete = game->last_complete_epoch_day;

    br_reset_route(game);
    game->stamina = 92u;
    game->hunger = 82u;
    game->sanity = 76u;
    game->cash = 48u;
    game->inventory[BR_ITEM_ALMOND] = 2u;
    game->inventory[BR_ITEM_BREAD] = 2u;
    game->inventory[BR_ITEM_BATTERY] = 2u;
    game->equipped[0] = BR_ITEM_ALMOND;
    game->equipped[1] = BR_ITEM_BREAD;
    game->equipped[2] = BR_ITEM_BATTERY;
    game->equipped_count = 3u;
    game->rng = seed ? seed : 1u;
    game->death_count = deaths;
    game->research_count = research;
    game->entity_count = entities;
    game->relic_count = relics;
    game->palette = palette;
    game->social_enabled = social_enabled;
    game->encounter_count = encounter_count;
    memcpy(game->encounters, encounters, sizeof(encounters));
    br_copy(game->name, sizeof(game->name), name);
    br_copy(game->city, sizeof(game->city), city);
    game->age = age;
    game->birthday_month = month;
    game->birthday_day = day;
    game->interests = interests;
    game->total_steps = total_steps;
    game->last_seen_epoch_day = epoch_day;
    game->last_complete_epoch_day = last_complete;
    game->setup_complete = 1u;
    br_log(game, "新的CH成员接管设备");
}

bool br_use_item(br_game_t *game, br_item_t item)
{
    if ((unsigned)item >= BR_ITEM_COUNT || game->inventory[item] == 0u) return false;
    if (item == BR_ITEM_ALMOND) {
        game->hunger = br_clamp_u8((int)game->hunger + 24);
        game->sanity = br_clamp_u8((int)game->sanity + 3);
    } else if (item == BR_ITEM_BREAD) {
        game->hunger = br_clamp_u8((int)game->hunger + 16);
        game->stamina = br_clamp_u8((int)game->stamina + 6);
    } else {
        game->stamina = br_clamp_u8((int)game->stamina + 14);
    }
    --game->inventory[item];
    br_log(game, "使用了一件携带补给");
    return true;
}

bool br_buy_item(br_game_t *game, br_item_t item)
{
    static const uint32_t prices[BR_ITEM_COUNT] = {12u, 8u, 10u};
    if ((unsigned)item >= BR_ITEM_COUNT || game->inventory[item] >= 99u) return false;
    uint32_t price = prices[item];
    if (game->sanity >= 80u) price = price * 70u / 100u;
    else if (game->sanity >= 50u) price = price * 80u / 100u;
    else if (game->sanity >= 20u) price = price * 90u / 100u;
    if (game->cash < price) return false;
    game->cash -= price;
    ++game->inventory[item];
    br_log(game, "完成一次黑市补给交易");
    return true;
}

bool br_set_social_enabled(br_game_t *game, bool enabled)
{
    game->social_enabled = enabled ? 1u : 0u;
    br_log(game, enabled ? "擦肩广播已开启" : "擦肩广播已关闭");
    return true;
}

static int br_find_encounter(const br_game_t *game, uint32_t social_id)
{
    for (uint8_t i = 0; i < game->encounter_count; ++i) {
        if (game->encounters[i].social_id == social_id) return i;
    }
    return -1;
}

bool br_record_encounter(br_game_t *game, uint32_t social_id,
                         const char *name, const char *city)
{
    if (!game->social_enabled || social_id == 0u || social_id == game->self_social_id) {
        return false;
    }
    int found = br_find_encounter(game, social_id);
    if (found >= 0) {
        br_encounter_t *record = &game->encounters[found];
        if (record->encounters < 65535u) ++record->encounters;
        br_copy(record->name, sizeof(record->name), name);
        br_copy(record->city, sizeof(record->city), city);
        return true;
    }
    if (game->encounter_count >= BR_MAX_ENCOUNTERS) return false;
    br_encounter_t *record = &game->encounters[game->encounter_count++];
    record->social_id = social_id;
    record->encounters = 1u;
    br_copy(record->name, sizeof(record->name), name);
    br_copy(record->city, sizeof(record->city), city);
    br_log(game, "擦肩卡已录入通讯录");
    return true;
}

void br_clear_encounters(br_game_t *game)
{
    memset(game->encounters, 0, sizeof(game->encounters));
    game->encounter_count = 0;
    br_log(game, "擦肩记录已清空");
}

uint8_t br_event_choices(uint8_t choices[3])
{
    choices[0] = BR_EVENT_CHOICE_OBSERVE;
    choices[1] = BR_EVENT_CHOICE_AVOID;
    choices[2] = BR_EVENT_CHOICE_CONTACT;
    return 3u;
}

const char *br_event_title(const br_game_t *game)
{
    switch (game->event_kind) {
    case BR_EVENT_ANOMALY: return "空间异常";
    case BR_EVENT_ENTITY: return "遭遇实体";
    case BR_EVENT_CACHE: return "CH缓存点";
    case BR_EVENT_LOOT: return "补给事件";
    case BR_EVENT_TRACE: return "记录残页";
    default: return "巡检中";
    }
}

const char *br_event_body(const br_game_t *game)
{
    switch (game->event_kind) {
    case BR_EVENT_ANOMALY:
        return "门牌从08变成09。要记下这扇门吗？";
    case BR_EVENT_ENTITY:
        return "无脸员工停在拐角，向你举起工牌。";
    case BR_EVENT_CACHE:
        return "墙后出现CH补给箱，封条仍在使用。";
    default:
        return "终端正在处理步数记录。";
    }
}

const char *br_last_log(const br_game_t *game, uint8_t reverse_index)
{
    if (game->log_count == 0u || reverse_index >= game->log_count) return "";
    uint8_t logical = (uint8_t)(game->log_count - 1u - reverse_index);
    uint8_t index = (uint8_t)((game->log_head + logical) % BR_MAX_LOGS);
    return game->logs[index];
}

const char *br_item_name(br_item_t item)
{
    switch (item) {
    case BR_ITEM_ALMOND: return "杏仁水";
    case BR_ITEM_BREAD: return "面包";
    case BR_ITEM_BATTERY: return "电池";
    default: return "未知";
    }
}
