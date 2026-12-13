#include "backroom_game.h"
#include "backroom_ui.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    br_game_t game;
    br_game_init(&game, 12345u);
    br_set_epoch_day(&game, 100u);
    assert(!game.setup_complete);
    br_set_identity(&game, "测试员", "上海", 24u, 7u, 12u);
    br_complete_setup(&game);
    assert(game.setup_complete);

    assert(br_start_expedition(&game, 100u));
    assert(!br_start_expedition(&game, 100u));
    assert(game.phase == BR_PHASE_EXPEDITION);

    (void)br_add_steps(&game, 499u, 100u);
    assert(game.route_steps == 499u);
    assert(game.daily_steps == 499u);
    (void)br_add_steps(&game, 1u, 100u);
    assert(game.events_seen == 1u);
    assert(game.phase == BR_PHASE_EXPEDITION);

    uint8_t guard = 0;
    while (game.phase != BR_PHASE_SUMMARY && game.phase != BR_PHASE_DEAD && guard++ < 8u) {
        if (game.phase == BR_PHASE_EVENT) {
            assert(br_resolve_event(&game, BR_EVENT_CHOICE_AVOID));
        } else {
            (void)br_add_steps(&game, 500u, 100u);
        }
    }
    assert(game.phase == BR_PHASE_SUMMARY);
    assert(game.last_complete_epoch_day == 100u);
    assert(!br_can_start(&game, 100u));
    br_return_to_safe(&game);
    assert(br_can_start(&game, 101u));

    assert(br_set_social_enabled(&game, true));
    assert(br_record_encounter(&game, 900u, "旅人", "杭州"));
    assert(br_record_encounter(&game, 900u, "旅人二号", "杭州"));
    assert(game.encounter_count == 1u);
    assert(game.encounters[0].encounters == 2u);
    assert(!strcmp(game.encounters[0].name, "旅人二号"));
    br_clear_encounters(&game);
    assert(game.encounter_count == 0u);

    br_game_init(&game, 777u);
    br_set_epoch_day(&game, 200u);
    br_ui_t ui;
    br_ui_init(&ui, &game);
    assert(ui.view == BR_VIEW_SETUP);
    while (ui.view == BR_VIEW_SETUP) br_ui_click(&ui, &game);
    assert(ui.view == BR_VIEW_SAFE);
    ui.cursor = 7u;
    br_ui_click(&ui, &game);
    assert(ui.view == BR_VIEW_SETTINGS);
    ui.cursor = 1u;
    br_ui_click(&ui, &game);
    assert(ui.view == BR_VIEW_CONFIRM_SOCIAL);
    assert(ui.cursor == 1u);
    ui.cursor = 0u;
    br_ui_click(&ui, &game);
    assert(game.social_enabled);
    assert(ui.view == BR_VIEW_SETTINGS);
    br_ui_back(&ui, &game);
    ui.cursor = 8u;
    br_ui_click(&ui, &game);
    assert(ui.view == BR_VIEW_CONFIRM_EXIT);
    ui.cursor = 0u;
    br_ui_click(&ui, &game);
    assert(br_ui_take_exit(&ui));
    ui.exit_to_game_menu = false;
    ui.view = BR_VIEW_SAFE;
    ui.cursor = 0u;
    br_ui_click(&ui, &game);
    assert(ui.view == BR_VIEW_ENTRY);
    br_ui_click(&ui, &game);
    assert(ui.view == BR_VIEW_LOADOUT);
    ui.cursor = 3u;
    br_ui_click(&ui, &game);
    assert(ui.view == BR_VIEW_EXPEDITION);

    game.hunger = 0u;
    game.stamina = 1u;
    game.phase = BR_PHASE_EXPEDITION;
    game.events_seen = 0u;
    game.route_steps = 0u;
    game.queued_steps = 100u;
    (void)br_process_pending(&game);
    assert(game.phase == BR_PHASE_DEAD);

    puts("backroom_game tests passed");
    return 0;
}
