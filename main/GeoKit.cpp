#include "GeoKit.h"
#include "RgbBlend.h"
#include "MathLUT.h"

// Composite one soft-edge sample into a destination pixel per blend mode.
static inline void composite(Rgb& dst, Rgb color, uint8_t inten, BlendMode mode) {
    switch (mode) {
        case BLEND_ADD:    dst = rgbAdd(dst, rgbScale(color, inten));    break;
        case BLEND_SCREEN: dst = rgbScreen(dst, rgbScale(color, inten)); break;
        case BLEND_MAX:    dst = rgbMax(dst, rgbScale(color, inten));    break;
        case BLEND_LERP:   dst = rgbLerp(dst, color, inten);             break; // translucent
    }
}

void geoSplatBlock(Rgb* buf, uint16_t n, const GeoObject& o, Rgb color,
                   BlendMode mode, uint8_t gain, bool wrap) {
    const int32_t EDGE = 2 << 16;                 // Q16.16 soft-edge width (2 LEDs)
    int32_t range = (int32_t)n << 16;
    int32_t half  = o.halfw;
    int32_t reach = half + EDGE;
    int32_t cLED  = o.pos >> 16;
    int32_t rLED  = (reach >> 16) + 1;
    for (int32_t k = -rLED; k <= rLED; k++) {
        int32_t li   = cLED + k;
        int32_t liQ  = li << 16;
        int32_t dist = liQ - o.pos; if (dist < 0) dist = -dist;
        if (wrap && dist > range / 2) dist = range - dist;   // shortest way round the ring
        uint8_t inten;
        if (dist <= half) {
            inten = 255;                          // solid core
        } else {
            int32_t beyond = dist - half;
            if (beyond >= EDGE) continue;
            uint8_t tt = (uint8_t)(((int64_t)beyond * 255) / EDGE);
            inten = (uint8_t)(255 - smoothstep8(tt));         // smooth falloff to 0
        }
        if (gain != 255) inten = scale8(inten, gain);
        if (inten == 0) continue;
        int32_t idx = li;
        if (wrap) { idx %= n; if (idx < 0) idx += n; }
        else if (idx < 0 || idx >= (int32_t)n) continue;
        composite(buf[(uint16_t)idx], color, inten, mode);
    }
}

void geoElasticCollide(GeoObject& a, GeoObject& b) {
    int32_t d    = b.pos - a.pos;
    int32_t dist = d < 0 ? -d : d;
    int32_t mind = a.halfw + b.halfw;
    if (dist >= mind) return;                     // not overlapping

    // Exchange velocities only when the pair is actually closing, so objects
    // that are still overlapping but already separating don't re-collide.
    int32_t rel = a.vel - b.vel;
    bool approaching = (d > 0) ? (rel > 0) : (rel < 0);
    if (approaching) {
        int64_t m1 = a.mass, m2 = b.mass;
        int64_t v1 = a.vel,  v2 = b.vel;
        int64_t sum = m1 + m2; if (sum <= 0) sum = 1;
        a.vel = (int32_t)(((m1 - m2) * v1 + 2 * m2 * v2) / sum);
        b.vel = (int32_t)(((m2 - m1) * v2 + 2 * m1 * v1) / sum);
    }

    // Separate along the contact axis so they no longer overlap (equal split).
    int32_t pen = mind - dist;
    int32_t dir = (d >= 0) ? 1 : -1;              // b sits on +dir side of a
    a.pos -= dir * (pen / 2);
    b.pos += dir * (pen / 2);
}
