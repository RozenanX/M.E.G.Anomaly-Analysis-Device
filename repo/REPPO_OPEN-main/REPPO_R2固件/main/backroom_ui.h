#pragma once

#include "backroom_game.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BR_VIEW_SETUP = 0,
    BR_VIEW_SAFE,
    BR_VIEW_ENTRY,
    BR_VIEW_LOADOUT,
    BR_VIEW_EXPEDITION,
    BR_VIEW_EVENT,
    BR_VIEW_SUMMARY,
    BR_VIEW_DEAD,
    BR_VIEW_MEG,
    BR_VIEW_CONTAINMENT,
    BR_VIEW_CODEX,
    BR_VIEW_RESEARCH,
    BR_VIEW_RELICS,
    BR_VIEW_COMMS,
    BR_VIEW_MAIL,
    BR_VIEW_CONTACTS,
    BR_VIEW_ENCOUNTERS,
    BR_VIEW_SOCIAL_SETTINGS,
    BR_VIEW_MARKET,
    BR_VIEW_SHOP,
    BR_VIEW_ALLEY,
    BR_VIEW_DINER,
    BR_VIEW_FLEA,
    BR_VIEW_BAR,
    BR_VIEW_ITEMS,
    BR_VIEW_EQUIPMENT,
    BR_VIEW_STATUS,
    BR_VIEW_DECOR,
    BR_VIEW_SETTINGS,
    BR_VIEW_DEBUG,
    BR_VIEW_CONFIRM_EXIT,
    BR_VIEW_CONFIRM_SOCIAL,
    BR_VIEW_CONFIRM_CLEAR_ENCOUNTERS,
    BR_VIEW_COUNT,
} br_view_t;

typedef struct {
    br_view_t view;
    uint8_t cursor;
    uint8_t scroll;
    uint8_t setup_field;
    uint16_t toast_ms;
    bool dirty;
    bool exit_to_game_menu;
    br_view_t confirm_parent;
    char toast[40];
} br_ui_t;

void br_ui_init(br_ui_t *ui, const br_game_t *game);
void br_ui_turn(br_ui_t *ui, br_game_t *game, int delta);
bool br_ui_click(br_ui_t *ui, br_game_t *game);
void br_ui_back(br_ui_t *ui, br_game_t *game);
void br_ui_tick(br_ui_t *ui, br_game_t *game, uint32_t elapsed_ms);
void br_ui_notify(br_ui_t *ui, const char *message);
uint8_t br_ui_menu_count(const br_ui_t *ui);
const char *br_ui_menu_label(const br_ui_t *ui, uint8_t index);
const char *br_ui_title(const br_ui_t *ui);
bool br_ui_take_exit(br_ui_t *ui);

#ifdef __cplusplus
}
#endif
