#include "config.h"
#include "esp_log.h"
#include "LedStripHal.h"
#include "DisplayTask.h"
#include "GenerateTask.h"
#include "RemoteReceiver.h"
#include "NvsStore.h"
#include "MathLUT.h"
#include "hal_time.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char* TAG = "chimera";
static LedStripHal strip;

// Fire a deferred single-press action for dual-action button `p`.
// (Only touches volatile scalars / request flags — safe from the main task.)
static void fireSingle(uint8_t p) {
    if (p == WizButton::S1) { g_req_next = true; }
    else if (p == WizButton::BRIGHT_UP)   { uint16_t v=(uint16_t)g_brightness+26; g_brightness = v>255?255:(uint8_t)v; }
    else if (p == WizButton::BRIGHT_DOWN) { int16_t v=(int16_t)g_brightness-26;  g_brightness = v<12?12:(uint8_t)v; }
}

extern "C" void app_main(void) {
    nvsInit();
    mathLutInit();
    ESP_LOGI(TAG, "\n-- CHIMERA (ESP-IDF, ESP32-C3) --");
    ESP_LOGI(TAG, "LEDs=%d  pin=%d  target=%d fps", LED_COUNT, LED_DATA_PIN, TARGET_FPS);

    ESP_ERROR_CHECK(strip.begin(LED_DATA_PIN, LED_COUNT));
    displayTaskStart(&strip);
    remoteReceiverInit();          // may block up to REMOTE_PAIRING_TIMEOUT_MS
    generateTaskStart();
    ESP_LOGI(TAG, "engine running");

    const uint32_t DTAP = 700;           // double-tap window (ms)
    uint8_t  pend = 0; uint32_t pend_ms = 0;   // deferred single-press (dual-action buttons)
    uint32_t night_last = 0;
    uint32_t last_heap = 0;
    for (;;) {
        uint8_t b;
        while ((b = remoteGetButton()) != 0) {
            uint32_t now = millis();
            // canonicalize ALT variants
            if (b == WizButton::BRIGHT_UP_ALT)   b = WizButton::BRIGHT_UP;
            if (b == WizButton::BRIGHT_DOWN_ALT) b = WizButton::BRIGHT_DOWN;
            if (b == WizButton::ON_ALT)          b = WizButton::ON;
            if (b == WizButton::OFF_ALT)         b = WizButton::OFF;
            switch (b) {
                case WizButton::ON:  g_leds_on = true;  ESP_LOGI(TAG,"ON");  break;
                case WizButton::OFF: g_leds_on = false; ESP_LOGI(TAG,"OFF"); break;
                case WizButton::S2:  // thumbs up
                    g_req_fav = true;
                    ESP_LOGI(TAG,"favorite+"); break;
                case WizButton::S3:  // thumbs down
                    g_req_boring = true;
                    ESP_LOGI(TAG,"boring"); break;
                case WizButton::S4: { // play a favorite
                    g_req_playfav = true;
                    ESP_LOGI(TAG,"play-fav"); break; }
                case WizButton::NIGHT:
                    if (night_last != 0 && now - night_last < DTAP) {      // double-tap
                        bool entering = !g_solid_mode;
                        g_solid_mode = !g_solid_mode;
                        if (entering) g_solid_idx = 0;
                        night_last = 0;
                        ESP_LOGI(TAG,"solid=%d", (int)g_solid_mode);
                    } else {                             // single
                        night_last = now;
                        if (g_solid_mode) g_solid_idx = (uint8_t)((g_solid_idx + 1) & 3);
                    }
                    break;
                case WizButton::S1:            // single=next / double=color-shock
                case WizButton::BRIGHT_UP:     // single=brightness+ / double=speed x2
                case WizButton::BRIGHT_DOWN:   // single=brightness- / double=speed /2
                    if (pend == b && (now - pend_ms) < DTAP) {   // double-tap
                        if (b == WizButton::S1) { g_req_shock = true; ESP_LOGI(TAG,"shock"); }
                        else if (b == WizButton::BRIGHT_UP)   { float s=g_evo_speed*2.0f; g_evo_speed=s>4.0f?4.0f:s; ESP_LOGI(TAG,"speed %.2f",(double)g_evo_speed); }
                        else                                   { float s=g_evo_speed*0.5f; g_evo_speed=s<0.25f?0.25f:s; ESP_LOGI(TAG,"speed %.2f",(double)g_evo_speed); }
                        pend = 0;
                    } else {                                    // defer single
                        if (pend && pend != b) fireSingle(pend);
                        pend = b; pend_ms = now;
                    }
                    break;
                default: ESP_LOGI(TAG,"btn 0x%02X", b); break;
            }
        }
        // fire deferred single once the double-tap window closes
        uint32_t now = millis();
        if (pend && (now - pend_ms) >= DTAP) {
            fireSingle(pend);
            pend = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
        if (now - last_heap > 60000) { last_heap = now;
            ESP_LOGI(TAG,"[heap] free=%u min=%u",(unsigned)esp_get_free_heap_size(),(unsigned)esp_get_minimum_free_heap_size()); }
    }
}
