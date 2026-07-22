#pragma once
#include <stdint.h>
void     mathLutInit();
uint32_t xrng(uint32_t& s);
int16_t  sin16i(uint16_t phase);   // Q1.15, full turn = 65536
uint8_t  sin8i(uint8_t phase);     // 0..255 sine
uint8_t  smoothstep8(uint8_t t);
uint8_t  gauss8(uint8_t x);
uint8_t  gamma8(uint8_t v);
static inline uint8_t clamp8(int32_t v){ return v<0?0:(v>255?255:(uint8_t)v); }
static inline uint8_t lerp8(uint8_t a,uint8_t b,uint8_t t){ return (uint8_t)(((uint16_t)a*(255-t)+(uint16_t)b*t)/255); }
static inline uint8_t scale8(uint8_t v,uint8_t s){ return (uint8_t)(((uint16_t)v*s)>>8); }
static inline uint8_t qadd8(uint8_t a,uint8_t b){ uint16_t s=(uint16_t)a+b; return s>255?255:(uint8_t)s; }
