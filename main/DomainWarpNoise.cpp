#include "DomainWarpNoise.h"
#include "MathLUT.h"

static inline uint8_t hash8(uint32_t i, uint32_t s) {
    uint32_t h = i * 2654435761u ^ s;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    return (uint8_t)h;
}
static uint8_t vnoise(uint32_t xq8, uint32_t s) {   // xq8 = position in Q8.8
    uint32_t ix = xq8 >> 8; uint8_t fx = (uint8_t)(xq8 & 0xFF);
    uint8_t a = hash8(ix, s), b = hash8(ix + 1, s);
    return lerp8(a, b, smoothstep8(fx));
}
static uint8_t fbm(uint32_t xq8, uint32_t s) {       // 3 octaves, normalized 0..255
    uint16_t v = vnoise(xq8, s);
    v += vnoise(xq8 * 2u, s + 1u) >> 1;
    v += vnoise(xq8 * 4u, s + 2u) >> 2;
    uint16_t norm = (uint16_t)(v * 4u / 7u);         // 1 + 1/2 + 1/4 = 7/4
    return norm > 255 ? 255 : (uint8_t)norm;
}

void DomainWarpNoise::reset(uint16_t n, uint32_t seed) {
    _n = n; uint32_t r = seed; _seed = xrng(r); _scroll = 0; _wscroll = 0;
}
void DomainWarpNoise::step(uint8_t* field, float speed, uint32_t /*t_ms*/) {
    _scroll  += (uint32_t)(40.0f * speed);
    _wscroll += (uint32_t)(25.0f * speed);
    const uint32_t SCALE = 38;    // ~0.15 in Q8.8 per LED
    const uint32_t K     = 6;     // warp strength
    for (uint16_t i = 0; i < _n; i++) {
        uint32_t x  = (uint32_t)i * SCALE + _scroll;
        uint8_t  q  = fbm(x + _wscroll, _seed);
        uint32_t xw = x + (uint32_t)q * K;
        field[i]    = fbm(xw, _seed);
    }
}
