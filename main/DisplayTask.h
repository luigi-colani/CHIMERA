#pragma once
#include <stdint.h>
#include "config.h"
#include "LedStripHal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

extern Rgb framebuf[2][LED_COUNT];
extern volatile uint8_t disp_idx, gen_idx;
extern SemaphoreHandle_t frame_ready_sem;
extern volatile uint8_t g_brightness;   // 0..255 master brightness
extern volatile bool    g_leds_on;

void displayTaskStart(LedStripHal* strip);
