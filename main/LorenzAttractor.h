#pragma once
#include <stdint.h>
#include "sim_config.h"

// Lorenz Strange Attractor — chaotic parameter driver.
//
// dx/dt = σ(y − x)
// dy/dt = x(ρ − z) − y
// dz/dt = x·y − β·z
//
// The trajectory never repeats; sensitive dependence on initial conditions
// means the LED engine's parameter space is permanently unique per power-on.
//
// Output maps (x, y, z) to:
//   f, k   → Gray-Scott feed/kill parameters
//   hue    → base LED hue
//   sat    → LED saturation modulation
//   val    → LED brightness modulation
//
// Integration:
//   ESP32-C3 → Euler (fast, low memory)
//   ESP32-S3 → Runge-Kutta 4 (higher accuracy, longer attractor coherence)
//   [this port targets ESP32-C3 only: Euler, LORENZ_USE_RK4 undefined]

struct LorenzOutput {
    float   f;       // Gray-Scott feed  [0.020, 0.060]
    float   k;       // Gray-Scott kill  [0.050, 0.070]
    uint8_t hue;     // base hue [0, 255]
    uint8_t sat;     // saturation modulation [0, 255]
    uint8_t val;     // brightness modulation [0, 255]
};

class LorenzAttractor {
public:
    LorenzAttractor();

    // Seed from esp_random(), warm-up 1000 steps to reach the attractor basin
    void randomize();

    // Advance N_LORENZ_STEPS × speed_mult integration steps
    void step(float speed_mult = 1.0f);

    // ESN feedback: perturb σ, ρ, β within safe bounds
    void perturbParams(float d_sigma, float d_rho, float d_beta);

    const LorenzOutput& output() const { return _out; }

    // Raw attractor state accessor (added for field-engine port)
    void getState(float& ox, float& oy, float& oz) const { ox = x; oy = y; oz = z; }

private:
    float x, y, z;
    float sigma, rho, beta;

    void integrateEuler(float dt);
#ifdef LORENZ_USE_RK4
    void integrateRK4(float dt);
#endif
    void updateOutput();

    LorenzOutput _out;

    static constexpr float SIGMA0 = 10.0f;
    static constexpr float RHO0   = 28.0f;
    static constexpr float BETA0  = 2.6667f;  // 8/3
    static constexpr float DT     = 0.005f;
};
