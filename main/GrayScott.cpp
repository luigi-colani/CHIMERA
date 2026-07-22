#include "GrayScott.h"
#include "ReactionDiffusion.h"
#include "MathLUT.h"

GrayScott::~GrayScott() {
    delete _rd;
}

void GrayScott::reset(uint16_t n, uint32_t seed) {
    if (_rd) delete _rd;
    _n = n;
    _rd = new ReactionDiffusion(n);
    uint32_t r = seed;
    // Pick a Turing regime from the seed: spots / stripes / coral / maze.
    static const float FK[4][2] = {
        {0.035f, 0.065f},
        {0.030f, 0.062f},
        {0.025f, 0.060f},
        {0.039f, 0.058f},
    };
    uint32_t idx = xrng(r) % 4;
    _rd->setParams(FK[idx][0], FK[idx][1]);
    _rd->randomize(seed);
}

void GrayScott::step(uint8_t* field, float speed, uint32_t t_ms) {
    (void)t_ms;
    _rd->simulate(speed);
    for (uint16_t i = 0; i < _n; i++) field[i] = _rd->getV(i);
}
