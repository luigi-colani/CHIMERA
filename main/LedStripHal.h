#pragma once
#include <stdint.h>
#include "esp_err.h"
#include "led_strip.h"

struct Rgb { uint8_t r, g, b; };

class LedStripHal {
public:
    esp_err_t begin(int gpio, uint16_t count);
    void setPixel(uint16_t i, Rgb c);
    void clear();
    void refresh();
private:
    led_strip_handle_t _strip = nullptr;
    uint16_t _count = 0;
};
