#include "GenerateTask.h"
#include "DisplayTask.h"
#include "hal_time.h"
#include "config.h"
#include "MathLUT.h"
#include "esp_random.h"
#include "esp_log.h"
#include "Scene.h"
#include "SceneStore.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

volatile float g_evo_speed = 1.0f;
Orchestrator g_orch;
Colorizer    g_colorizer;
SceneStore   g_store;
volatile bool     g_solid_mode     = false;
volatile uint8_t  g_solid_idx      = 0;
volatile uint32_t g_flash_until_ms = 0;
volatile uint8_t  g_flash_kind     = 0;
volatile bool g_req_next    = false;
volatile bool g_req_shock   = false;
volatile bool g_req_fav     = false;
volatile bool g_req_boring  = false;
volatile bool g_req_playfav = false;

static void generateTaskFn(void*) {
    for (;;) {
        float    speed = g_evo_speed;
        uint32_t now   = millis();
        if (g_req_next)    { g_req_next = false;    g_orch.forceNext(); }
        if (g_req_shock)   { g_req_shock = false;   g_colorizer.forceShock(); }
        if (g_req_fav)     { g_req_fav = false;     g_store.addFavorite(g_orch.currentScene()); g_flash_kind = 1; g_flash_until_ms = now + 300; }
        if (g_req_boring)  { g_req_boring = false;  g_store.block(g_orch.currentScene()); g_orch.forceNext(); g_flash_kind = 2; g_flash_until_ms = now + 300; }
        if (g_req_playfav) { g_req_playfav = false; Scene s; if (g_store.randomFavorite(esp_random(), &s)) g_orch.loadScene(s); }
        if (g_solid_mode) {
            static const Rgb SOLID[4] = {{255,0,0},{0,255,0},{0,0,255},{255,255,255}};
            Rgb c = SOLID[g_solid_idx & 3];
            for (uint16_t i = 0; i < LED_COUNT; i++) framebuf[gen_idx][i] = c;
        } else {
            // Refresh the palette LUT BEFORE the Orchestrator consumes it, then
            // let the Orchestrator produce final color directly into framebuf
            // (it owns colorization now so scalar and RGB scenes composite
            // uniformly). Palette now leads the frame it colors by one tick
            // (previously it lagged) — benign.
            g_colorizer.update(now, speed);
            g_orch.step(framebuf[gen_idx], speed, now);
        }
        // Report the currently running algorithm over serial — edge-triggered on
        // change, plus a 15 s heartbeat. Done here (the GENERATE task owns g_orch)
        // so we never read a generator pointer the engine might be deleting.
        {
            static const char* s_last_name = nullptr;
            static uint32_t     s_last_log  = 0;
            const char* cur = g_solid_mode ? "solid-color" : g_orch.currentName();
            if (cur != s_last_name || now - s_last_log >= 15000) {
                s_last_name = cur;
                s_last_log  = now;
                ESP_LOGI("running", "algorithm: %s", cur);
            }
        }
        // head-flash overlay (no driver call, no delay)
        if (now < g_flash_until_ms) {
            Rgb fc = (g_flash_kind == 1) ? Rgb{0,255,0} : Rgb{255,0,0};
            for (uint16_t i = 0; i < 10 && i < LED_COUNT; i++) framebuf[gen_idx][i] = fc;
        }
        uint8_t tmp = disp_idx; disp_idx = gen_idx; gen_idx = tmp;
        xSemaphoreGive(frame_ready_sem);
        vTaskDelay(pdMS_TO_TICKS(1000 / TARGET_FPS));
    }
}

void generateTaskStart() {
    g_colorizer.begin(esp_random());
    g_store.begin();
    g_orch.begin(LED_COUNT, esp_random(), &g_colorizer, &g_store);
    xTaskCreate(generateTaskFn, "GENERATE", 8192, nullptr, 5, nullptr);
}
