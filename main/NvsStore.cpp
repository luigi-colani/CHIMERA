#include "NvsStore.h"
#include "nvs_flash.h"
#include "nvs.h"
#include <string.h>

void nvsInit() {
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
}
bool nvsGetBlob(const char* key, void* out, size_t len) {
    nvs_handle_t h; if (nvs_open("chimera", NVS_READONLY, &h) != ESP_OK) return false;
    size_t sz = 0; bool ok = false;
    if (nvs_get_blob(h, key, nullptr, &sz) == ESP_OK && sz == len)
        ok = nvs_get_blob(h, key, out, &sz) == ESP_OK;
    nvs_close(h); return ok;
}
void nvsSetBlob(const char* key, const void* in, size_t len) {
    nvs_handle_t h; if (nvs_open("chimera", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_blob(h, key, in, len); nvs_commit(h); nvs_close(h);
}
uint8_t nvsGetU8(const char* key, uint8_t def) {
    nvs_handle_t h; if (nvs_open("chimera", NVS_READONLY, &h) != ESP_OK) return def;
    uint8_t v = def; nvs_get_u8(h, key, &v); nvs_close(h); return v;
}
void nvsSetU8(const char* key, uint8_t v) {
    nvs_handle_t h; if (nvs_open("chimera", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u8(h, key, v); nvs_commit(h); nvs_close(h);
}
