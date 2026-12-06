#include "display.h"
#include "ws2812.pio.h"

namespace hw::display {

namespace {

// LED strip.
constexpr uint WS2812_PIN = 7;

// Runtime config options.
struct PIOConfig {
    PIO pio;
    uint sm;
    uint offset;
} s_config;

// RGB encoded data to send to the LED strip.
static_assert(WIDTH * HEIGHT == 96);
uint32_t s_display[WIDTH * HEIGHT];

} // namespace

void init() {
    // Grab a free PIO and upload our program to it.
    const bool led_success = pio_claim_free_sm_and_add_program_for_gpio_range(
        &ws2812_program, // program
        &s_config.pio, &s_config.sm, &s_config.offset, // output settings
        WS2812_PIN, 1, // single pin
        true
    );
    hard_assert(led_success);

    // Initialise the program.
    ws2812_program_init(
        s_config.pio, s_config.sm, s_config.offset, // settings
        WS2812_PIN, // pin
        800'000, // by spec
        false // not RGBW
    );

    // Clear it out.
    for (uint32_t & val : s_display) {
        val = 0;
    }
}

void update() {
    // noop
}

void set_pixel(Coord pos, Colour col) {
    hard_assert(pos.x < WIDTH);
    hard_assert(pos.y < HEIGHT);

    // Reduce max brightness because it's very bright.
    col.r /= 4;
    col.g /= 4;
    col.b /= 4;

    // Encode the RGB value as the LED strip expects to see it.
    const uint32_t grb = (uint32_t(col.g) << 24) | (uint32_t(col.r) << 16) | (uint32_t(col.b) << 8);

    // (0,0) is bottom left.
    const uint8_t idx = (HEIGHT - 1 - pos.y) * WIDTH + pos.x;
    s_display[idx] = grb;
}

void submit() {
    const auto config = s_config;
    for (uint32_t val : s_display) {
        // Submit this encoded value to the PIO program, which will bitbash it to the LED strip.
        pio_sm_put_blocking(config.pio, config.sm, val);
    }
}

} // namespace hw::display

