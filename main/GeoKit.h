#pragma once
#include <stdint.h>
#include "LedStripHal.h"   // Rgb
#include "GeoObject.h"

// Heavier shared routines for the geometric generator family (one linked copy).
// Inline hot primitives live in GeoObject.h / RgbBlend.h; these larger,
// widely-reused routines live here.

enum BlendMode : uint8_t {
    BLEND_ADD    = 0,   // saturating additive — overlapping objects brighten
    BLEND_SCREEN = 1,   // screen — softer brightening, no hard clip
    BLEND_MAX    = 2,   // brightest-wins per channel — opaque-ish
    BLEND_LERP   = 3,   // alpha blend by soft-edge intensity — translucent mixing
};

// Read a base color out of the shared palette LUT.
static inline Rgb geoSampleColor(const Rgb* lut256, uint8_t index) { return lut256[index]; }

// Draw one soft-edged colored block into buf using the given blend mode.
//   o.pos / o.halfw : Q16.16 center & half-width
//   color           : the object's (already sampled/tinted) base color
//   gain            : 0..255 overall brightness multiplier for this splat
//   wrap            : true = cyclic strip (indices mod n); false = clip at ends
void geoSplatBlock(Rgb* buf, uint16_t n, const GeoObject& o, Rgb color,
                   BlendMode mode, uint8_t gain, bool wrap);

// Resolve a 1-D elastic collision between two objects (velocity exchange by
// mass) and separate them so they no longer overlap. No-op if not overlapping.
void geoElasticCollide(GeoObject& a, GeoObject& b);
