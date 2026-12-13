#include "backroom_game.h"
#include "backroom_storage.h"
#include "nvs.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    char name[16];
    uint32_t value;
    bool used;
} fake_entry_t;

static fake_entry_t entries[1024];
static char namespace_name[32];

esp_err_t nvs_open(const char *name, nvs_open_mode_t mode, nvs_handle_t *handle)
{
    (void)mode;
    if (namespace_name[0] == '\0') snprintf(namespace_name, sizeof(namespace_name), "%s", name);
    if (strcmp(namespace_name, name)) return ESP_FAIL;
    *handle = 1;
    return ESP_OK;
}

esp_err_t nvs_get_u32(nvs_handle_t handle, const char *key, uint32_t *value)
{
    (void)handle;
    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); ++i) {
        if (entries[i].used && !strcmp(entries[i].name, key)) {
            *value = entries[i].value;
            return ESP_OK;
        }
    }
    return ESP_ERR_NVS_NOT_FOUND;
}

esp_err_t nvs_set_u32(nvs_handle_t handle, const char *key, uint32_t value)
{
    (void)handle;
    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); ++i) {
        if (entries[i].used && !strcmp(entries[i].name, key)) {
            entries[i].value = value;
            return ESP_OK;
        }
    }
    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); ++i) {
        if (!entries[i].used) {
            entries[i].used = true;
            snprintf(entries[i].name, sizeof(entries[i].name), "%s", key);
            entries[i].value = value;
            return ESP_OK;
        }
    }
    return ESP_FAIL;
}

void nvs_close(nvs_handle_t handle) { (void)handle; }
esp_err_t nvs_commit(nvs_handle_t handle) { (void)handle; return ESP_OK; }

int main(void)
{
    br_game_t saved;
    br_game_init(&saved, 42u);
    br_set_epoch_day(&saved, 321u);
    br_set_identity(&saved, "存档员", "南京", 31u, 9u, 18u);
    br_complete_setup(&saved);
    saved.cash = 777u;
    saved.daily_steps = 1500u;
    backroom_storage_bind(&saved);
    backroom_storage_mark_dirty();
    backroom_storage_poll(100u);

    br_game_t restored;
    br_game_init(&restored, 1u);
    assert(backroom_storage_load(&restored));
    assert(restored.magic == saved.magic);
    assert(restored.version == saved.version);
    assert(restored.cash == 777u);
    assert(restored.daily_steps == 1500u);
    assert(!strcmp(restored.name, "存档员"));
    assert(!strcmp(restored.city, "南京"));

    puts("backroom_storage tests passed");
    return 0;
}
