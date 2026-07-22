#pragma once
#include "FieldGenerator.h"
class ElementaryCA : public FieldGenerator {
public:
    ~ElementaryCA() override;
    void reset(uint16_t n, uint32_t seed) override;
    void step(uint8_t* field, float speed, uint32_t t_ms) override;
    const char* name() const override { return "eca"; }
    size_t stateBytes() const override { return _n ? (size_t)_n*3 : 0; }
private:
    uint16_t _n = 0;
    uint8_t* _cells = nullptr;
    uint8_t* _next  = nullptr;
    uint8_t* _age   = nullptr;
    uint8_t  _rule = 30;
    uint32_t _last_gen_ms = 0;
};
