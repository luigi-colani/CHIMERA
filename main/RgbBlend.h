#pragma once
#include <stdint.h>
#include "LedStripHal.h"   // Rgb
#include "MathLUT.h"       // scale8, lerp8, qadd8

// Per-channel RGB compositing helpers — the geometric generators mix real
// colors here (this is what makes "red block over blue -> magenta" happen).
// All integer, all inline: safe in the per-LED hot loop. Also reused by the
// Orchestrator morph cross-fade.

static inline Rgb rgbAdd(Rgb a, Rgb b) {            // saturating additive
    return Rgb{ qadd8(a.r, b.r), qadd8(a.g, b.g), qadd8(a.b, b.b) };
}
static inline Rgb rgbScreen(Rgb a, Rgb b) {         // 1-(1-a)(1-b): brightens, no hard clip
    return Rgb{ (uint8_t)(255 - scale8((uint8_t)(255 - a.r), (uint8_t)(255 - b.r))),
                (uint8_t)(255 - scale8((uint8_t)(255 - a.g), (uint8_t)(255 - b.g))),
                (uint8_t)(255 - scale8((uint8_t)(255 - a.b), (uint8_t)(255 - b.b))) };
}
static inline Rgb rgbLerp(Rgb a, Rgb b, uint8_t t) {// alpha blend a->b by t/255
    return Rgb{ lerp8(a.r, b.r, t), lerp8(a.g, b.g, t), lerp8(a.b, b.b, t) };
}
static inline Rgb rgbMax(Rgb a, Rgb b) {            // brightest-wins per channel
    return Rgb{ a.r > b.r ? a.r : b.r, a.g > b.g ? a.g : b.g, a.b > b.b ? a.b : b.b };
}
static inline Rgb rgbScale(Rgb a, uint8_t s) {      // dim by s/255
    return Rgb{ scale8(a.r, s), scale8(a.g, s), scale8(a.b, s) };
}
