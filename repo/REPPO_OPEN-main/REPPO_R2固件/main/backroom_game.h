#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BR_ROUTE_TARGET_STEPS 2000u
#define BR_EVENT_STEP 500u
#define BR_EVENT_COUNT 4u
#define BR_MAX_ENCOUNTERS 16u
#define BR_MAX_LOGS 12u
#define BR_NAME_LEN 20u
#define BR_CITY_LEN 20u
#define BR_LOG_LEN 40u

typedef enum {
    BR_PHASE_SAFE = 0,
    BR_PHASE_EXPEDITION,
    BR_PHASE_EVENT,
    BR_PHASE_SUMMARY,
    BR_PHASE_DEAD,
} br_phase_t;

typedef enum {
    BR_EVENT_NONE = 0,
    BR_EVENT_LOOT,
    BR_EVENT_TRACE,
    BR_EVENT_ANOMALY,
    BR_EVENT_ENTITY,
    BR_EVENT_CACHE,
} br_event_kind_t;

typedef enum {
    BR_EVENT_CHOICE_NONE = 0,
    BR_EVENT_CHOICE_OBSERVE,
    BR_EVENT_CHOICE_AVOID,
    BR_EVENT_CHOICE_CONTACT,
} br_event_choice_t;

typedef enum {
    BR_ITEM_ALMOND = 0,
    BR_ITEM_BREAD,
    BR_ITEM_BATTERY,
    BR_ITEM_COUNT,
} br_item_t;

typedef enum {
    BR_PALETTE_OLIVE = 0,
    BR_PALETTE_WHITE,
    BR_PALETTE_AMBER,
    BR_PALETTE_RED,
    BR_PALETTE_PAPER,
    BR_PALETTE_COUNT,
} br_palette_id_t;

typedef struct {
    uint32_t social_id;
    uint16_t encounters;
    char name[BR_NAME_LEN];
    char city[BR_CITY_LEN];
} br_encounter_t;

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t setup_complete;
    uint8_t age;
    uint8_t birthday_month;
    uint8_t birthday_day;
    uint8_t interests;
    uint8_t palette;

    char name[BR_NAME_LEN];
    char city[BR_CITY_LEN];

    uint8_t hunger;
    uint8_t stamina;
    uint8_t sanity;
    uint32_t cash;

    uint32_t total_steps;
    uint32_t daily_steps;
    uint32_t last_seen_epoch_day;
    uint32_t route_started_epoch_day;
    uint32_t last_complete_epoch_day;

    uint8_t phase;
    uint32_t route_steps;
    uint32_t queued_steps;
    uint8_t events_seen;
    uint8_t event_kind;
    uint8_t event_ordinal;
    uint8_t event_choice;

    uint8_t inventory[BR_ITEM_COUNT];
    uint8_t equipped[3];
    uint8_t equipped_count;

    uint8_t research_count;
    uint8_t entity_count;
    uint8_t relic_count;
    uint8_t death_count;

    uint8_t social_enabled;
    uint32_t self_social_id;
    uint8_t encounter_count;
    br_encounter_t encounters[BR_MAX_ENCOUNTERS];

    uint8_t log_head;
    uint8_t log_count;
    char logs[BR_MAX_LOGS][BR_LOG_LEN];

    uint32_t rng;
} br_game_t;

typedef enum {
    BR_STEP_RESULT_NONE = 0,
    BR_STEP_RESULT_EVENT = 1u << 0,
    BR_STEP_RESULT_SUMMARY = 1u << 1,
    BR_STEP_RESULT_DEAD = 1u << 2,
    BR_STEP_RESULT_STATE_CHANGED = 1u << 3,
} br_step_result_t;

void br_game_init(br_game_t *game, uint32_t seed);
void br_set_epoch_day(br_game_t *game, uint32_t epoch_day);
void br_set_identity(br_game_t *game, const char *name, const char *city,
                     uint8_t age, uint8_t birthday_month, uint8_t birthday_day);
void br_complete_setup(br_game_t *game);

bool br_can_start(const br_game_t *game, uint32_t epoch_day);
bool br_start_expedition(br_game_t *game, uint32_t epoch_day);
uint32_t br_add_steps(br_game_t *game, uint32_t steps, uint32_t epoch_day);
uint32_t br_process_pending(br_game_t *game);
bool br_resolve_event(br_game_t *game, br_event_choice_t choice);
void br_return_to_safe(br_game_t *game);
void br_respawn(br_game_t *game);

bool br_use_item(br_game_t *game, br_item_t item);
bool br_buy_item(br_game_t *game, br_item_t item);
bool br_set_social_enabled(br_game_t *game, bool enabled);
bool br_record_encounter(br_game_t *game, uint32_t social_id,
                         const char *name, const char *city);
void br_clear_encounters(br_game_t *game);

uint8_t br_event_choices(uint8_t choices[3]);
const char *br_event_title(const br_game_t *game);
const char *br_event_body(const br_game_t *game);
const char *br_last_log(const br_game_t *game, uint8_t reverse_index);
const char *br_item_name(br_item_t item);

#ifdef __cplusplus
}
#endif
