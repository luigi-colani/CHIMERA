#pragma once
#include "FieldGenerator.h"
class Physarum : public FieldGenerator {
public:
    ~Physarum() override;
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "physarum"; }
    size_t stateBytes() const override { return _n ? (size_t)_n*2 : 0; }
private:
    static constexpr int NA = 12;   // agents
    uint16_t _n = 0;
    uint8_t* _trail = nullptr;
    uint8_t* _tmp   = nullptr;
    int32_t  _pos[NA];   // Q16.16
    int8_t   _dir[NA];   // +1 / -1
};
