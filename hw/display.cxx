#include "hw/display.h"
#include "ws2812.pio.h"

#include <hardware/timer.h>
#include <algorithm>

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

// If we redraw too often then the LEDs aren't on for long enough.
uint32_t s_redraw_timeout;
bool s_dirty;

void redraw_if_necessary() {
    if (!s_dirty || s_redraw_timeout > 0) return;
    s_dirty = false;

    const auto config = s_config;
    for (uint32_t val : s_display) {
        // Submit this encoded value to the PIO program, which will bitbash it to the LED strip.
        pio_sm_put_blocking(config.pio, config.sm, val);
    }

    // RES is 50us, redraw takes <200us, but LED stabilisation seems to take a lot longer.
    s_redraw_timeout = 5'000;
}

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
    clear(Colour{0, 0, 0});

    // Force a redraw.
    s_redraw_timeout = 0;
    redraw_if_necessary();
}

void update(uint32_t dt) {
    const uint32_t tick = std::min(dt, s_redraw_timeout);
    s_redraw_timeout -= tick;
    redraw_if_necessary();
}

void set_pixel(Coord pos, Colour col) {
    hard_assert(pos.x < WIDTH);
    hard_assert(pos.y < HEIGHT);

    // (0,0) is top left.
    const uint8_t idx = pos.y * WIDTH + pos.x;
    s_display[idx] = col.encode();

    s_dirty = true;
}

void draw_image(Coord pos, Size size, const Colour * data) {
    hard_assert(pos.x + size.x <= WIDTH);
    hard_assert(pos.y + size.y <= HEIGHT);

    const uint8_t idx = pos.y * WIDTH + pos.x;
    uint32_t * base = s_display + idx;
    for (uint8_t sy = 0; sy < size.y; sy++) {
        uint32_t * line = base;
        for (uint8_t sx = 0; sx < size.x; sx++) {
            *line = data->encode();
            line++;
            data++;
        }
        base += WIDTH;
    }
    s_dirty = true;
}

void clear(Colour col) {
    const uint32_t c = col.encode();
    for (uint32_t & val : s_display) {
        val = c;
    }

    s_dirty = true;
}

std::span<uint32_t, WIDTH> line_data(uint8_t y) {
    hard_assert(y < HEIGHT);
    s_dirty = true;
    uint32_t * start = s_display + y * WIDTH;
    return std::span<uint32_t, WIDTH>{start, WIDTH};
}

std::span<uint32_t, WIDTH * HEIGHT> raw_data() {
    s_dirty = true;
    return s_display;
}

} // namespace hw::display

