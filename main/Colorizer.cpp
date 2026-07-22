#include "Colorizer.h"
#include <math.h>
#include <string.h>
#include "MathLUT.h"
#include "hal_time.h"
#include "esp_random.h"
#include "esp_log.h"

static inline float f16(uint32_t& r) { return (xrng(r) & 0xFFFF) / 65535.0f; }

// Timing ranges (wall-clock, not speed-scaled).
static constexpr uint32_t SEED_MIN_MS = 30000u,  SEED_SPAN_MS = 60000u;   // 30–90 s
static constexpr uint32_t MOOD_MIN_MS = 120000u, MOOD_SPAN_MS = 180000u;  // 2–5 min
static constexpr uint32_t BLEND_MIN_MS = 10000u, BLEND_SPAN_MS = 30000u;  // 10–40 s

// Build one full 256-entry palette LUT from (type, seed). Two types remain:
//   0 = pastel (bright, low amplitude), 1 = strong/neon (saturated, high amp).
void Colorizer::buildLut(Rgb* dst, uint8_t mood, uint32_t seed) {
    float a[3], b[3], c[3], d[3];
    uint32_t r = seed;
    for (int k = 0; k < 3; ++k) {
        if (mood == 1) {
            // strong / neon: saturated, high-amplitude, higher spatial frequency
            a[k] = 0.40f + f16(r) * 0.20f;                       // 0.40..0.60
            b[k] = 0.35f + f16(r) * 0.15f;                       // 0.35..0.50
            c[k] = 0.5f * (1 + (xrng(r) % 4));                   // 0.5..2.0
            d[k] = f16(r);
        } else {
            // pastel: bright, low-amplitude
            a[k] = 0.60f + f16(r) * 0.25f;                       // 0.60..0.85
            b[k] = 0.08f + f16(r) * 0.12f;                       // 0.08..0.20
            c[k] = 0.5f * (1 + (xrng(r) % 2));                   // 0.5 or 1.0
            d[k] = f16(r);
        }
    }
    for (int t = 0; t < 256; ++t) {
        float tt = t / 255.f;
        uint8_t ch[3];
        for (int k = 0; k < 3; ++k) {
            float v = a[k] + b[k] * cosf(6.2831853f * (c[k] * tt + d[k]));
            if (v < 0.f) v = 0.f;
            if (v > 1.f) v = 1.f;
            ch[k] = gamma8((uint8_t)lroundf(v * 255.f));
        }
        dst[t] = Rgb{ch[0], ch[1], ch[2]};
    }
    dst[0] = Rgb{0, 0, 0};   // true black at the low end, always
}

void Colorizer::composeDisplayed(uint8_t alpha) {
    for (int i = 0; i < 256; ++i) {
        _lut[i].r = lerp8(_lutFrom[i].r, _lutTo[i].r, alpha);
        _lut[i].g = lerp8(_lutFrom[i].g, _lutTo[i].g, alpha);
        _lut[i].b = lerp8(_lutFrom[i].b, _lutTo[i].b, alpha);
    }
}

// Begin a crossfade to a new palette. Snapshots whatever is *currently
// displayed* as the source, so re-triggering mid-blend never pops.
void Colorizer::startTransition(uint8_t mood, uint32_t seed, uint32_t t_ms, uint32_t dur_ms) {
    memcpy(_lutFrom, _lut, sizeof(_lutFrom));
    _mood   = mood;
    _seedTo = seed;
    buildLut(_lutTo, mood, seed);
    _blend_start_ms = t_ms;
    _blend_dur_ms   = dur_ms ? dur_ms : 1;
    _blending       = true;
}

// Immediate jump (boot / shock): both buffers and the display become the new
// palette, no crossfade.
void Colorizer::snapTo(uint8_t mood, uint32_t seed, uint32_t now) {
    _mood   = mood;
    _seedTo = seed;
    buildLut(_lutTo, mood, seed);
    memcpy(_lutFrom, _lutTo, sizeof(_lutFrom));
    memcpy(_lut,     _lutTo, sizeof(_lut));
    _blending      = false;
    _seed_next_ms  = now + SEED_MIN_MS + (esp_random() % SEED_SPAN_MS);
    _mood_next_ms  = now + MOOD_MIN_MS + (esp_random() % MOOD_SPAN_MS);
}

void Colorizer::begin(uint32_t palette_seed) {
    snapTo((uint8_t)(esp_random() & 1), palette_seed, millis());
}

void Colorizer::update(uint32_t t_ms, float /*speed*/) {
    if (t_ms >= _mood_next_ms) {
        // Type switch: random pastel/strong, fresh seed, blend 10–40 s.
        uint8_t nm = (uint8_t)(esp_random() & 1);
        startTransition(nm, esp_random(), t_ms, BLEND_MIN_MS + (esp_random() % BLEND_SPAN_MS));
        _mood_next_ms = t_ms + MOOD_MIN_MS + (esp_random() % MOOD_SPAN_MS);
        _seed_next_ms = t_ms + SEED_MIN_MS + (esp_random() % SEED_SPAN_MS);
        ESP_LOGI("palette", "type=%s", nm ? "strong" : "pastel");
    } else if (t_ms >= _seed_next_ms) {
        // Seed reroll: keep the current type, new random palette, blend 10–40 s.
        startTransition(_mood, esp_random(), t_ms, BLEND_MIN_MS + (esp_random() % BLEND_SPAN_MS));
        _seed_next_ms = t_ms + SEED_MIN_MS + (esp_random() % SEED_SPAN_MS);
    }

    if (_blending) {
        uint32_t el = t_ms - _blend_start_ms;
        if (el >= _blend_dur_ms) {
            memcpy(_lut,     _lutTo, sizeof(_lut));
            memcpy(_lutFrom, _lutTo, sizeof(_lutFrom));
            _blending = false;
        } else {
            uint8_t a = smoothstep8((uint8_t)((uint64_t)el * 255u / _blend_dur_ms));
            composeDisplayed(a);
        }
    }
}

void Colorizer::forceShock() {
    snapTo((uint8_t)(esp_random() & 1), esp_random(), millis());
}

void Colorizer::render(const uint8_t* field, Rgb* out, uint16_t n) {
    for (uint16_t i = 0; i < n; ++i) {
        out[i] = _lut[field[i]];
    }
}
