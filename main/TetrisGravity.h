#pragma once
#include "FieldGenerator.h"
#include "config.h"        // LED_COUNT (pile buffer)
#include "LedStripHal.h"   // Rgb

// Pieces fall from the far end and settle onto a growing pile at the near end;
// when the pile fills the strip it clears and starts over. Geometric accretion
// and collapse. The live falling piece composites over the pile with rgbMax.
// RGB generator.
class TetrisGravity : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t*, float, uint32_t) override {}
    bool isRgb() const override { return true; }
    void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) override;
    const char* name() const override { return "geo-tetris"; }
private:
    uint16_t _n = 0;
    uint32_t _rng = 1;
    Rgb      _pile[LED_COUNT];   // settled colors, indices [0, _H)
    int32_t  _H = 0;             // pile height (LED count)
    int32_t  _fpos = 0;          // Q16.16 bottom of the falling piece
    int32_t  _len = 3;           // falling piece length (LEDs)
    int32_t  _grav = 40000;      // Q16.16 fall speed per frame
    uint8_t  _curHue = 0;
    void spawn();
};
