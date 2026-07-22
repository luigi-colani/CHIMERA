#pragma once
#include <stdint.h>

// ─── Hardware ────────────────────────────────────────────────────────────────
#define LED_COUNT          200        // WS2812B LED count
#define LED_DATA_PIN       2          // WS2812B data GPIO. Seeed XIAO ESP32-C3:
                                       // silkscreen "D0" = GPIO2. Named LED_DATA_PIN
                                       // (never bare DATA_PIN).
#define LED_COLOR_ORDER_GRB 1

// ─── Timing / performance ────────────────────────────────────────────────────
#define TARGET_FPS         30
#define BRIGHTNESS_DEFAULT 128         // 0–255 initial master brightness
#define FRAME_PERIOD_MS    (1000 / TARGET_FPS)

// ─── ESP-NOW remote ──────────────────────────────────────────────────────────
#define REMOTE_PAIRING_TIMEOUT_MS 4000   // boot pairing scan window
#define REMOTE_DEDUP_WINDOW_MS    500    // sequence-number dedup window
