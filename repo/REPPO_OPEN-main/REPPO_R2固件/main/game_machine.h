#pragma once

#include <stdbool.h>
#include <stdint.h>

/* Called after lv_task_handler(), with lvgl_mutex already held. */
void game_machine_poll(void);

/* Called from the same main task, outside lvgl_mutex; never touches widgets. */
void game_machine_led_poll(void);

/* Same main task, outside lvgl_mutex. Defers Flash I/O until gameplay stops. */
void game_machine_storage_poll(void);

/* Safe for the IMU task: true while screen_game owns the session. */
bool game_machine_is_open(void);
bool game_machine_request_back(void);

/* Browser-simulator helpers. Real step detection will feed the same event path. */
bool game_backroom_debug_start(void);
uint32_t game_backroom_debug_steps(uint32_t steps);
bool game_backroom_debug_encounter(void);
bool game_backroom_debug_profile(const char *name, const char *city);
