#pragma once

#include "backroom_game.h"
#include <stdbool.h>
#include <stdint.h>

bool backroom_storage_load(br_game_t *game);
void backroom_storage_bind(br_game_t *game);
void backroom_storage_unbind(void);
void backroom_storage_mark_dirty(void);
void backroom_storage_poll(uint32_t now_ms);

