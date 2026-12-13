/* Versioned save data for the carried Backrooms game.
 *
 * The browser NVS adapter exposes u32 values, so the state is serialized as a
 * sequence of words. The layout is private to this firmware host and is guarded
 * by both a magic number and a version before it replaces the in-memory state.
 */
#include "backroom_storage.h"

#include "esp_err.h"
#include "nvs.h"
#include <stdio.h>
#include <string.h>

#define BR_NVS_NAMESPACE "Backroom"
#define BR_SAVE_MAGIC 0x42524D31u
#define BR_SAVE_VERSION 1u
#define BR_SAVE_WORDS ((sizeof(br_game_t) + sizeof(uint32_t) - 1u) / sizeof(uint32_t))
#define BR_SAVE_RETRY_MS 3000u

static br_game_t *s_game;
static bool s_dirty;
static bool s_retry;
static uint32_t s_last_attempt;

static void save_key(char *buffer, size_t capacity, uint32_t index)
{
    snprintf(buffer, capacity, "w%03lu", (unsigned long)index);
}

bool backroom_storage_load(br_game_t *game)
{
    nvs_handle_t handle;
    if (nvs_open(BR_NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) return false;

    uint32_t words[BR_SAVE_WORDS];
    bool ok = true;
    char key[8];
    for (uint32_t i = 0; i < BR_SAVE_WORDS; ++i) {
        save_key(key, sizeof(key), i);
        if (nvs_get_u32(handle, key, &words[i]) != ESP_OK) {
            ok = false;
            break;
        }
    }
    nvs_close(handle);
    if (!ok) return false;

    br_game_t loaded;
    memcpy(&loaded, words, sizeof(loaded));
    if (loaded.magic != BR_SAVE_MAGIC || loaded.version != BR_SAVE_VERSION) return false;
    if (loaded.phase > BR_PHASE_DEAD || loaded.encounter_count > BR_MAX_ENCOUNTERS ||
        loaded.log_count > BR_MAX_LOGS || loaded.log_head >= BR_MAX_LOGS) {
        return false;
    }
    *game = loaded;
    return true;
}

void backroom_storage_bind(br_game_t *game)
{
    s_game = game;
    s_dirty = false;
    s_retry = false;
    s_last_attempt = 0;
}

void backroom_storage_unbind(void)
{
    s_game = NULL;
    s_dirty = false;
    s_retry = false;
}

void backroom_storage_mark_dirty(void)
{
    s_dirty = true;
}

void backroom_storage_poll(uint32_t now_ms)
{
    if (!s_game || !s_dirty) return;
    if (s_retry && now_ms - s_last_attempt < BR_SAVE_RETRY_MS) return;
    s_last_attempt = now_ms;

    uint32_t words[BR_SAVE_WORDS];
    memset(words, 0, sizeof(words));
    memcpy(words, s_game, sizeof(*s_game));
    /* A valid save always has a stable header, independent of struct padding. */
    words[0] = BR_SAVE_MAGIC;

    nvs_handle_t handle;
    esp_err_t err = nvs_open(BR_NVS_NAMESPACE, NVS_READWRITE, &handle);
    char key[8];
    if (err == ESP_OK) {
        for (uint32_t i = 0; i < BR_SAVE_WORDS; ++i) {
            save_key(key, sizeof(key), i);
            err = nvs_set_u32(handle, key, words[i]);
            if (err != ESP_OK) break;
        }
        if (err == ESP_OK) err = nvs_commit(handle);
        nvs_close(handle);
    }
    if (err == ESP_OK) {
        s_dirty = false;
        s_retry = false;
    } else {
        s_retry = true;
    }
}
