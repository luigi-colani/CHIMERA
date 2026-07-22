#include "ElementaryCA.h"
#include "MathLUT.h"

ElementaryCA::~ElementaryCA() {
    delete[] _cells;
    delete[] _next;
    delete[] _age;
}

void ElementaryCA::reset(uint16_t n, uint32_t seed) {
    delete[] _cells;
    delete[] _next;
    delete[] _age;
    _n = n;
    _cells = new uint8_t[n];
    _next  = new uint8_t[n];
    _age   = new uint8_t[n];
    for (uint16_t i = 0; i < n; i++) {
        _cells[i] = 0;
        _next[i]  = 0;
        _age[i]   = 0;
    }
    uint32_t r = seed;
    static const uint8_t rules[4] = {30, 90, 110, 184};
    _rule = rules[xrng(r) % 4];
    _cells[n / 2] = 1;
    _last_gen_ms = 0;
}

void ElementaryCA::step(uint8_t* field, float speed, uint32_t t_ms) {
    uint32_t interval = (uint32_t)(150.0f / (speed <= 0.05f ? 0.05f : speed));
    if (t_ms - _last_gen_ms >= interval) {
        for (uint16_t i = 0; i < _n; i++) {
            uint16_t L = (i == 0) ? (uint16_t)(_n - 1) : (uint16_t)(i - 1);
            uint16_t R = (i == _n - 1) ? 0 : (uint16_t)(i + 1);
            uint8_t nb = (uint8_t)((_cells[L] << 2) | (_cells[i] << 1) | _cells[R]);
            _next[i] = (_rule >> nb) & 1;
        }
        uint8_t* tmp = _cells;
        _cells = _next;
        _next = tmp;
        for (uint16_t i = 0; i < _n; i++) {
            _age[i] = _cells[i] ? (uint8_t)(_age[i] < 250 ? _age[i] + 3 : 250) : 0;
        }
        _last_gen_ms = t_ms;
    }
    for (uint16_t i = 0; i < _n; i++) {
        field[i] = _cells[i] ? clamp8(90 + _age[i]) : 0;
    }
}
