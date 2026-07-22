#pragma once
#include <stdint.h>

// A geometric "object" that lives on the 1-D strip: a colored block with
// sub-pixel position and velocity. Shared by the object-based geometric
// generators (colliders, mixers, cradle, billiards, gravity, magnets, ...).
//
// Position/velocity/halfwidth are Q16.16 fixed-point (LED units << 16), so the
// C3 never touches the FPU in the hot loop. `mass` is a small integer weight
// (1..~16) used by the 1-D elastic collision solver — kept out of Q16.16 to
// keep the collision arithmetic small. `hue` indexes the shared palette LUT.
struct GeoObject {
    int32_t pos;      // Q16.16 center position, [0, n<<16)
    int32_t vel;      // Q16.16 per-frame velocity
    int32_t halfw;    // Q16.16 half-width of the block
    int32_t mass;     // integer weight for collisions (>=1)
    int32_t charge;   // signed charge/polarity for force generators (0 if unused)
    uint8_t hue;      // palette LUT index for the object's base color
};

// Advance position by velocity, scaled by the global evolution speed.
static inline void geoIntegrate(GeoObject& o, float speed) {
    o.pos += (int32_t)((float)o.vel * speed);
}

// Cyclic wrap into [0, n<<16) — for generators that treat the strip as a ring.
static inline void geoWrap(GeoObject& o, uint16_t n) {
    int32_t range = (int32_t)n << 16;
    while (o.pos < 0)      o.pos += range;
    while (o.pos >= range) o.pos -= range;
}

// Reflect off the two ends of the strip (block edge kept inside [0, n)).
static inline void geoWallBounce(GeoObject& o, uint16_t n) {
    int32_t range = (int32_t)n << 16;
    if (o.pos < o.halfw)             { o.pos = o.halfw;          o.vel = -o.vel; }
    else if (o.pos > range - o.halfw){ o.pos = range - o.halfw;  o.vel = -o.vel; }
}

// Do two blocks currently overlap? (linear metric, no wrap)
static inline bool geoOverlap(const GeoObject& a, const GeoObject& b) {
    int32_t d = a.pos - b.pos; if (d < 0) d = -d;
    return d < (a.halfw + b.halfw);
}

// Shortest signed distance from->to on a ring of length `range` (Q16.16),
// result in [-range/2, range/2]. Used by the force-field generators.
static inline int32_t geoRingDelta(int32_t from, int32_t to, int32_t range) {
    int32_t d = to - from;
    while (d >  range / 2) d -= range;
    while (d < -range / 2) d += range;
    return d;
}
