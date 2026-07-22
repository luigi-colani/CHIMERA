#include "LedStripHal.h"

esp_err_t LedStripHal::begin(int gpio, uint16_t count) {
    _count = count;
    led_strip_config_t sc = {};
    sc.strip_gpio_num = gpio;
    sc.max_leds = count;
    sc.led_model = LED_MODEL_WS2812;
    sc.color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB;
    sc.flags.invert_out = false;

    led_strip_rmt_config_t rc = {};
    rc.clk_src = RMT_CLK_SRC_DEFAULT;
    rc.resolution_hz = 10 * 1000 * 1000;
    rc.mem_block_symbols = 64;
    rc.flags.with_dma = false;
    return led_strip_new_rmt_device(&sc, &rc, &_strip);
}
void LedStripHal::setPixel(uint16_t i, Rgb c) { led_strip_set_pixel(_strip, i, c.r, c.g, c.b); }
void LedStripHal::clear()   { led_strip_clear(_strip); }
void LedStripHal::refresh() { led_strip_refresh(_strip); }
