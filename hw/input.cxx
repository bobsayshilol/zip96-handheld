#include "hw/input.h"
#include <hardware/gpio.h>
#include <initializer_list>

namespace hw::input {

namespace {

// Input pins.
constexpr uint A_PIN = 1;
constexpr uint B_PIN = 2;
constexpr uint UP_PIN = 14;
constexpr uint DOWN_PIN = 12;
constexpr uint LEFT_PIN = 13;
constexpr uint RIGHT_PIN = 15;

#define MASK(x) (uint32_t(1) << (x))

uint8_t read_all() {
#if PICO_RP2350 // see errata 9
    auto read_pin = [](uint pin) {
        gpio_set_input_enabled(pin, true);
        bool val = gpio_get(pin);
        gpio_set_input_enabled(pin, false);
        return val;
    };
#else
    // Read all pins in 1 go.
    const uint32_t all = gpio_get_all();
    auto read_pin = [all](uint pin) {
        return all & MASK(pin);
    };
#endif

    // TODO: debounce

    uint8_t mask = 0;
    if (read_pin(A_PIN))     mask |= Button::A;
    if (read_pin(B_PIN))     mask |= Button::B;
    if (read_pin(UP_PIN))    mask |= Button::Up;
    if (read_pin(DOWN_PIN))  mask |= Button::Down;
    if (read_pin(LEFT_PIN))  mask |= Button::Left;
    if (read_pin(RIGHT_PIN)) mask |= Button::Right;
    return mask;
}

} // namespace

uint8_t s_down_mask, s_held_mask;

void init() {
    // Setup button pins.
    constexpr uint32_t button_pins_mask =
        MASK(A_PIN) |
        MASK(B_PIN) |
        MASK(UP_PIN) |
        MASK(DOWN_PIN) |
        MASK(LEFT_PIN) |
        MASK(RIGHT_PIN) |
        0
    ;
    gpio_init_mask(button_pins_mask);
    gpio_set_dir_in_masked(button_pins_mask);
    for (uint pin : { A_PIN, B_PIN, UP_PIN, DOWN_PIN, LEFT_PIN, RIGHT_PIN }) {
        gpio_pull_down(pin);
#if PICO_RP2350 // see errata 9
        gpio_set_input_enabled(pin, false);
#endif
    }
}

void update() {
    const uint8_t new_mask = read_all();
    s_down_mask = new_mask & ~s_held_mask;
    s_held_mask = new_mask;
}

} // namespace hw::input

