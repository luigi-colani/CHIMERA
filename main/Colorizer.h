#pragma once
#include <stdint.h>
#include "LedStripHal.h"        // Rgb

// Colorizer — self-managing palette engine, fully DECOUPLED from the scene
// rotation. It maps a generator's 0..255 field to RGB through a 256-entry
// Inigo-Quilez cosine-palette LUT, gamma-corrected, with true black at index 0.
//
// The displayed LUT is always a crossfade between two generated palettes
// (_lutFrom -> _lutTo). Two independent clocks drive endless variety:
//   • seed reroll  every 30–90 s : keep the current TYPE, new random seed,
//                                   crossfade to it over a variable 10–40 s.
//   • type switch  every 2–5 min : pick a random TYPE (0 pastel / 1 strong),
//                                   fresh seed, crossfade over 10–40 s.
// render() and lut() are pure lookups into the composed LUT — no float in the
// per-LED hot loop. cosf is touched only when a source palette is (re)built,
// i.e. a few times per minute.

class Colorizer {
public:
    void begin(uint32_t palette_seed);
    void update(uint32_t t_ms, float speed);   // advances timers + crossfade
    void render(const uint8_t* field, Rgb* out, uint16_t n);  // out[i] = _lut[field[i]]
    const Rgb* lut() const { return _lut; }     // read-only composed LUT for RGB generators
    void forceShock();                          // immediate jump to a fresh random palette

    // Report-only (the palette no longer follows scenes; a Scene's stored
    // pseed/mood are not reapplied). Kept so Scene descriptors still populate.
    uint32_t currentPaletteSeed() const { return _seedTo; }
    uint8_t  currentMood() const { return _mood; }

private:
    Rgb _lut[256];        // composed (displayed) palette
    Rgb _lutFrom[256];    // crossfade source
    Rgb _lutTo[256];      // crossfade target
    uint8_t  _mood   = 0; // 0 = pastel, 1 = strong (neon)
    uint32_t _seedTo = 1;

    bool     _blending      = false;
    uint32_t _blend_start_ms = 0;
    uint32_t _blend_dur_ms   = 1;

    uint32_t _seed_next_ms = 0;   // next seed reroll  (30–90 s cadence)
    uint32_t _mood_next_ms = 0;   // next type switch  (2–5 min cadence)

    void buildLut(Rgb* dst, uint8_t mood, uint32_t seed);
    void startTransition(uint8_t mood, uint32_t seed, uint32_t t_ms, uint32_t dur_ms);
    void composeDisplayed(uint8_t alpha);
    void snapTo(uint8_t mood, uint32_t seed, uint32_t now);   // immediate, no blend
};
