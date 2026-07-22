#pragma once
#include <stdint.h>
#include <stddef.h>
struct Rgb;   // fwd-decl (defined in LedStripHal.h); RGB generators emit these
class FieldGenerator {
public:
    virtual ~FieldGenerator() {}
    virtual void reset(uint16_t n, uint32_t seed) = 0;
    virtual void step(uint8_t* field, float speed, uint32_t t_ms) = 0;
    virtual const char* name() const = 0;
    virtual size_t stateBytes() const { return 0; }

    // RGB path. Scalar generators leave these as-is and implement step().
    // RGB generators override isRgb()->true and implement stepRgb(), writing
    // final per-LED color directly and sampling base colors from the shared
    // palette LUT (lut256[0..255], from Colorizer::lut()).
    virtual bool isRgb() const { return false; }
    virtual void stepRgb(Rgb* out, const Rgb* lut256, float speed, uint32_t t_ms) {
        (void)out; (void)lut256; (void)speed; (void)t_ms;
    }
};
