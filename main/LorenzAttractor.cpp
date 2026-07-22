#include "LorenzAttractor.h"
#include "esp_random.h"
#include <math.h>

static inline float lerpf(float t, float a, float b) { return a + t * (b - a); }
static inline float normf(float v, float lo, float hi) {
    float t = (v - lo) / (hi - lo);
    return t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
}
static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

LorenzAttractor::LorenzAttractor() {
    sigma = SIGMA0; rho = RHO0; beta = BETA0;
    randomize();
}

void LorenzAttractor::randomize() {
    // Start near a known point in the attractor basin with small random offset
    uint32_t r = esp_random();
    x = 1.0f  + (float)(r & 0xFF) / 128.0f - 1.0f;
    y = 1.0f  + (float)((r >> 8)  & 0xFF) / 128.0f - 1.0f;
    z = 25.0f + (float)((r >> 16) & 0xFF) / 128.0f - 1.0f;
    // Warm up onto the attractor
    for (int i = 0; i < 2000; i++) integrateEuler(DT);
    updateOutput();
}

void LorenzAttractor::perturbParams(float d_sigma, float d_rho, float d_beta) {
    sigma = clampf(SIGMA0 + d_sigma,  7.0f, 13.0f);
    rho   = clampf(RHO0   + d_rho,  24.0f, 32.0f);
    beta  = clampf(BETA0  + d_beta,  2.0f,  3.5f);
}

void LorenzAttractor::step(float speed_mult) {
    int n = (int)(N_LORENZ_STEPS * speed_mult + 0.5f);
    if (n < 1) n = 1;
    for (int i = 0; i < n; i++) {
#ifdef LORENZ_USE_RK4
        integrateRK4(DT);
#else
        integrateEuler(DT);
#endif
    }
    updateOutput();
}

void LorenzAttractor::integrateEuler(float dt) {
    float dx = sigma * (y - x);
    float dy = x * (rho - z) - y;
    float dz = x * y - beta * z;
    x += dx * dt;
    y += dy * dt;
    z += dz * dt;
}

#ifdef LORENZ_USE_RK4
void LorenzAttractor::integrateRK4(float dt) {
    float k1x = sigma * (y - x),            k1y = x*(rho - z) - y,     k1z = x*y - beta*z;
    float x2 = x + 0.5f*dt*k1x, y2 = y + 0.5f*dt*k1y, z2 = z + 0.5f*dt*k1z;
    float k2x = sigma * (y2 - x2),          k2y = x2*(rho - z2) - y2,  k2z = x2*y2 - beta*z2;
    float x3 = x + 0.5f*dt*k2x, y3 = y + 0.5f*dt*k2y, z3 = z + 0.5f*dt*k2z;
    float k3x = sigma * (y3 - x3),          k3y = x3*(rho - z3) - y3,  k3z = x3*y3 - beta*z3;
    float x4 = x + dt*k3x,      y4 = y + dt*k3y,       z4 = z + dt*k3z;
    float k4x = sigma * (y4 - x4),          k4y = x4*(rho - z4) - y4,  k4z = x4*y4 - beta*z4;
    x += (dt/6.0f)*(k1x + 2*k2x + 2*k3x + k4x);
    y += (dt/6.0f)*(k1y + 2*k2y + 2*k3y + k4y);
    z += (dt/6.0f)*(k1z + 2*k2z + 2*k3z + k4z);
}
#endif

void LorenzAttractor::updateOutput() {
    _out.f   = lerpf(normf(x, -20.0f, 20.0f), 0.020f, 0.060f);
    _out.k   = lerpf(normf(y, -30.0f, 30.0f), 0.050f, 0.070f);
    _out.hue = (uint8_t)(normf(z,  0.0f, 50.0f) * 255.0f);
    _out.sat = (uint8_t)(fabsf(x) / 20.0f * 255.0f);
    _out.val = (uint8_t)(fabsf(y) / 30.0f * 200.0f + 55.0f);  // min brightness 55
}
