#pragma once
#include <stdint.h>
#include "sim_config.h"

// Gray-Scott Reaction-Diffusion, 1D (one cell per LED).
//
// Models two virtual chemical concentrations per cell:
//   U ("feed chemical")  ∈ [0, 1]
//   V ("kill chemical")  ∈ [0, 1]
//
// dU/dt = Du·∇²U − U·V² + f·(1−U)
// dV/dt = Dv·∇²V + U·V² − (f+k)·V
//
// Parameters f (feed) and k (kill) are driven live by the Lorenz attractor.
// Different (f, k) regimes produce: spots, stripes, coral, maze, waves.
//
// Arithmetic:
//   ESP32-C3 → Q8.8 fixed-point (uint16_t, 256 = 1.0)   [this port: C3 only]
//   ESP32-S3 → float

struct RDStats {
    uint8_t mean_U;
    uint8_t mean_V;
    uint8_t var_U;
    uint8_t var_V;
};

class ReactionDiffusion {
public:
    explicit ReactionDiffusion(uint16_t n_leds);
    ~ReactionDiffusion();

    // Randomize U/V initial conditions from esp_random()
    void randomize();

    // Randomize U/V initial conditions deterministically from a seed
    void randomize(uint32_t seed);

    // Set feed/kill parameters; called each frame from LorenzAttractor output
    void setParams(float f, float k);

    // Run N_RD_STEPS simulation steps, scaled by speed_mult
    void simulate(float speed_mult = 1.0f);

    // Compute per-frame statistics for ESN input
    RDStats computeStats() const;

    // Get scaled chemical concentrations for LED i (0–255)
    uint8_t getU(uint16_t i) const;
    uint8_t getV(uint16_t i) const;

    uint16_t numLeds;

private:
    void stepFixed();
    void stepFloat();

#ifdef RD_USE_FIXED_POINT
    // Q8.8: raw value / 256.0 = physical value; range [0, 256]
    uint16_t *U, *V, *Unext, *Vnext;
    int32_t  f_fp, k_fp;               // f, k scaled by 256
#else
    float   *U, *V, *Unext, *Vnext;
    float    _f, _k;
#endif

    static constexpr float DU = 0.16f;
    static constexpr float DV = 0.08f;
#ifdef RD_USE_FIXED_POINT
    static constexpr int32_t DU_FP = 41;  // 0.16 × 256
    static constexpr int32_t DV_FP = 20;  // 0.08 × 256
#endif
};
