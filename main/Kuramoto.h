#pragma once
#include "FieldGenerator.h"
class Kuramoto : public FieldGenerator {
public:
    ~Kuramoto() override;
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "kuramoto"; }
    size_t stateBytes() const override { return _n ? (size_t)_n*6 : 0; }
private:
    uint16_t _n = 0;
    uint16_t* _phase = nullptr;
    uint16_t* _next  = nullptr;
    uint16_t* _omega = nullptr;
    int32_t   _k = 80;    // coupling strength
};
