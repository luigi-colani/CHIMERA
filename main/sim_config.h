#pragma once

// Simulation step-count / arithmetic-mode config for the ported field engine
// (LorenzAttractor + ReactionDiffusion). These mirror the ESP32-C3 values
// from the original Arduino sketch's platform.h / config.h:
//   - C3 has no FPU  -> Gray-Scott RD runs in Q8.8 fixed point.
//   - C3 Lorenz integrator is Euler (LORENZ_USE_RK4 intentionally undefined).
//   - N_RD_STEPS / N_LORENZ_STEPS are the C3 per-frame step counts.

#define RD_USE_FIXED_POINT 1   // Q8.8 integer Gray-Scott path (no FPU on C3)
#define N_RD_STEPS          4  // Gray-Scott steps per frame (C3)
#define N_LORENZ_STEPS      10 // Lorenz integration steps per frame (C3)

// LORENZ_USE_RK4 deliberately NOT defined: C3 uses Euler integration.
