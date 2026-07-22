#pragma once
#include "FieldGenerator.h"
class FitzHughNagumo : public FieldGenerator {
public:
    ~FitzHughNagumo() override;
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "fhn"; }
    size_t stateBytes() const override { return _n ? (size_t)_n*8 : 0; }
private:
    uint16_t _n = 0;
    int16_t* _u = nullptr; int16_t* _v = nullptr;
    int16_t* _un = nullptr; int16_t* _vn = nullptr;
};
