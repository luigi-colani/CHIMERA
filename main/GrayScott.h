#pragma once
#include "FieldGenerator.h"

class ReactionDiffusion;

class GrayScott : public FieldGenerator {
public:
    ~GrayScott() override;
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "grayscott"; }
private:
    uint16_t _n = 0;
    ReactionDiffusion* _rd = nullptr;
};
