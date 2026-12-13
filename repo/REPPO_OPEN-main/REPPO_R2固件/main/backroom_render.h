#pragma once

#include "lvgl.h"
#include "backroom_game.h"
#include "backroom_ui.h"

void backroom_render(lv_draw_ctx_t *ctx, const lv_area_t *bounds,
                     const br_game_t *game, const br_ui_t *ui);

