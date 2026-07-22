#include "NeuralCA.h"
#include "NCAWeights.h"
#include "MathLUT.h"

void NeuralCA::reset(uint16_t n, uint32_t seed) {
    (void)seed;
    _n = n;
}

// TODO: replace with fixed-point per-LED matvec against baked int8 NCA_WEIGHTS
//       (perception: [state, signed neighbor diff] -> hidden ReLU -> delta), see NCAWeights.h.
void NeuralCA::step(uint8_t* field, float speed, uint32_t t_ms) {
    (void)speed;
    uint8_t base = (uint8_t)((t_ms / 24) & 0xFF);
    for (uint16_t i = 0; i < _n; i++) field[i] = sin8i((uint8_t)(base + i));
}
