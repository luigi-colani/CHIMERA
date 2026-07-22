#include "ReactionDiffusion.h"
#include "esp_random.h"
#include "MathLUT.h"
#include <algorithm>

static inline int32_t clampi32(int32_t v, int32_t lo, int32_t hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}
static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

ReactionDiffusion::ReactionDiffusion(uint16_t n) : numLeds(n) {
#ifdef RD_USE_FIXED_POINT
    U     = new uint16_t[n];
    V     = new uint16_t[n];
    Unext = new uint16_t[n];
    Vnext = new uint16_t[n];
    f_fp  = 35;   // 0.035 × 256 ≈ default coral/branching regime
    k_fp  = 64;   // 0.065 × 256 ≈ (rounded down)
#else
    U     = new float[n];
    V     = new float[n];
    Unext = new float[n];
    Vnext = new float[n];
    _f = 0.035f;
    _k = 0.065f;
#endif
    randomize();
}

ReactionDiffusion::~ReactionDiffusion() {
    delete[] U; delete[] V; delete[] Unext; delete[] Vnext;
}

void ReactionDiffusion::randomize() {
    randomize(esp_random());
}

void ReactionDiffusion::randomize(uint32_t seed) {
    // U = 1 everywhere, V = 0; seed 2-3 random V clusters spread across the strip.
    // Multiple seeds produce faster, richer pattern emergence — especially important
    // at small LED counts (50) where a single cluster can die out before spreading.
    // Deterministic: driven by xrng(r) seeded from the caller's seed, not esp_random(),
    // so the same seed always reproduces the same initial clusters.
    uint32_t r = seed ? seed : 1;
#ifdef RD_USE_FIXED_POINT
    for (uint16_t i = 0; i < numLeds; i++) { U[i] = 256; V[i] = 0; }
    uint8_t n_seeds = 2 + (uint8_t)(xrng(r) % 2);
    for (uint8_t s = 0; s < n_seeds; s++) {
        uint16_t seed_i = (uint16_t)(xrng(r) % numLeds);
        uint16_t span = 2 + (uint16_t)(xrng(r) % 5);
        for (uint16_t i = seed_i; i < seed_i + span && i < numLeds; i++) {
            V[i] = (uint16_t)(96 + (xrng(r) & 0x3F));
            U[i] = 256 - V[i];
        }
    }
#else
    for (uint16_t i = 0; i < numLeds; i++) { U[i] = 1.0f; V[i] = 0.0f; }
    uint8_t n_seeds = 2 + (uint8_t)(xrng(r) % 2);
    for (uint8_t s = 0; s < n_seeds; s++) {
        uint16_t seed_i = (uint16_t)(xrng(r) % numLeds);
        uint16_t span = 2 + (uint16_t)(xrng(r) % 5);
        for (uint16_t i = seed_i; i < seed_i + span && i < numLeds; i++) {
            V[i] = 0.375f + (float)(xrng(r) & 0x3F) / 256.0f;
            U[i] = 1.0f - V[i];
        }
    }
#endif
}

void ReactionDiffusion::setParams(float f, float k) {
#ifdef RD_USE_FIXED_POINT
    f_fp = (int32_t)(f * 256.0f + 0.5f);
    k_fp = (int32_t)(k * 256.0f + 0.5f);
#else
    _f = f;
    _k = k;
#endif
}

void ReactionDiffusion::simulate(float speed_mult) {
    int n = (int)(N_RD_STEPS * speed_mult + 0.5f);
    if (n < 1) n = 1;
    for (int s = 0; s < n; s++) {
#ifdef RD_USE_FIXED_POINT
        stepFixed();
#else
        stepFloat();
#endif
    }
}

#ifdef RD_USE_FIXED_POINT
void ReactionDiffusion::stepFixed() {
    for (uint16_t i = 0; i < numLeds; i++) {
        uint16_t L = (i == 0)            ? numLeds - 1 : i - 1;
        uint16_t R = (i == numLeds - 1)  ? 0            : i + 1;

        int32_t lapU = (int32_t)U[L] + U[R] - 2 * (int32_t)U[i];
        int32_t lapV = (int32_t)V[L] + V[R] - 2 * (int32_t)V[i];

        // U·V² in Q8.8: ((U·V)>>8)·V>>8, all values [0,256]
        int32_t uvv = (((int32_t)U[i] * V[i]) >> 8) * V[i] >> 8;

        int32_t dU = (DU_FP * lapU >> 8) - uvv + (f_fp * (256 - (int32_t)U[i]) >> 8);
        int32_t dV = (DV_FP * lapV >> 8) + uvv - ((f_fp + k_fp) * (int32_t)V[i] >> 8);

        Unext[i] = (uint16_t)clampi32((int32_t)U[i] + dU, 0, 256);
        Vnext[i] = (uint16_t)clampi32((int32_t)V[i] + dV, 0, 256);
    }
    // Pointer swap — no copy
    uint16_t *t = U; U = Unext; Unext = t;
    t = V; V = Vnext; Vnext = t;
}
#endif

#ifndef RD_USE_FIXED_POINT
void ReactionDiffusion::stepFloat() {
    for (uint16_t i = 0; i < numLeds; i++) {
        uint16_t L = (i == 0)            ? numLeds - 1 : i - 1;
        uint16_t R = (i == numLeds - 1)  ? 0            : i + 1;

        float lapU = U[L] + U[R] - 2.0f * U[i];
        float lapV = V[L] + V[R] - 2.0f * V[i];
        float uvv  = U[i] * V[i] * V[i];

        float dU = DU * lapU - uvv + _f * (1.0f - U[i]);
        float dV = DV * lapV + uvv - (_f + _k) * V[i];

        Unext[i] = clampf(U[i] + dU, 0.0f, 1.0f);
        Vnext[i] = clampf(V[i] + dV, 0.0f, 1.0f);
    }
    float *t = U; U = Unext; Unext = t;
    t = V; V = Vnext; Vnext = t;
}
#endif

RDStats ReactionDiffusion::computeStats() const {
    RDStats s = {0, 0, 0, 0};
    uint32_t sumU = 0, sumV = 0;
    for (uint16_t i = 0; i < numLeds; i++) {
        sumU += getU(i);
        sumV += getV(i);
    }
    s.mean_U = (uint8_t)(sumU / numLeds);
    s.mean_V = (uint8_t)(sumV / numLeds);

    uint32_t varU = 0, varV = 0;
    for (uint16_t i = 0; i < numLeds; i++) {
        int32_t du = (int32_t)getU(i) - s.mean_U;
        int32_t dv = (int32_t)getV(i) - s.mean_V;
        varU += (uint32_t)((du * du) >> 6);
        varV += (uint32_t)((dv * dv) >> 6);
    }
    s.var_U = (uint8_t)std::min(varU / numLeds, (uint32_t)255);
    s.var_V = (uint8_t)std::min(varV / numLeds, (uint32_t)255);
    return s;
}

uint8_t ReactionDiffusion::getU(uint16_t i) const {
#ifdef RD_USE_FIXED_POINT
    return (uint8_t)(U[i] > 255 ? 255 : U[i]);
#else
    return (uint8_t)(U[i] * 255.0f);
#endif
}

uint8_t ReactionDiffusion::getV(uint16_t i) const {
#ifdef RD_USE_FIXED_POINT
    return (uint8_t)(V[i] > 255 ? 255 : V[i]);
#else
    return (uint8_t)(V[i] * 255.0f);
#endif
}
