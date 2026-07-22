#include "DisplayTask.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

Rgb framebuf[2][LED_COUNT];
volatile uint8_t disp_idx = 0, gen_idx = 1;
SemaphoreHandle_t frame_ready_sem = nullptr;
volatile uint8_t g_brightness = BRIGHTNESS_DEFAULT;
volatile bool    g_leds_on = true;

static LedStripHal* s_strip = nullptr;

static inline uint8_t scale8(uint8_t v, uint8_t s) { return (uint8_t)(((uint16_t)v * s) >> 8); }

static void displayTaskFn(void*) {
    for (;;) {
        if (xSemaphoreTake(frame_ready_sem, portMAX_DELAY) != pdTRUE) continue;
        uint8_t idx = disp_idx;
        uint8_t br  = g_leds_on ? g_brightness : 0;
        for (uint16_t i = 0; i < LED_COUNT; i++) {
            Rgb c = framebuf[idx][i];
            s_strip->setPixel(i, Rgb{ scale8(c.r, br), scale8(c.g, br), scale8(c.b, br) });
        }
        s_strip->refresh();
    }
}

void displayTaskStart(LedStripHal* strip) {
    s_strip = strip;
    frame_ready_sem = xSemaphoreCreateBinary();
    xTaskCreate(displayTaskFn, "DISPLAY", 4096, nullptr, 10, nullptr);
}
