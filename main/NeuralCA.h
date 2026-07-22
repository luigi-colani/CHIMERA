#pragma once
#include "FieldGenerator.h"

// Interface-slot stub for a future Neural Cellular Automata generator.
// No weights are trained yet (see NCAWeights.h); step() writes a gentle,
// deliberately non-random placeholder pattern so this slot is visibly
// benign if it is ever selected. Gated out of the live rotation (id 11)
// until a real trained model is baked in.
class NeuralCA : public FieldGenerator {
public:
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "nca"; }
private:
    uint16_t _n = 0;
};
