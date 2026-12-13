#include "hw/input.h"

#include <hardware/gpio.h>

#include <algorithm>
#include <array>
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

constexpr uint32_t DEBOUNCE_US = 2'000;
uint32_t s_debouncers[6];

uint8_t read_all(uint32_t dt) {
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

    auto debounce_pin = [&](uint pin, uint32_t & debouncer) {
        if (!read_pin(pin)) {
            debouncer = 0;
        } else if (debouncer >= DEBOUNCE_US) {
            return true;
        } else {
            debouncer += dt;
        }
        return false;
    };

    uint8_t mask = 0;
    mask |= debounce_pin(A_PIN,     s_debouncers[0]) ? Button::A : 0;
    mask |= debounce_pin(B_PIN,     s_debouncers[1]) ? Button::B : 0;
    mask |= debounce_pin(UP_PIN,    s_debouncers[2]) ? Button::Up : 0;
    mask |= debounce_pin(DOWN_PIN,  s_debouncers[3]) ? Button::Down : 0;
    mask |= debounce_pin(LEFT_PIN,  s_debouncers[4]) ? Button::Left : 0;
    mask |= debounce_pin(RIGHT_PIN, s_debouncers[5]) ? Button::Right : 0;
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

    // Reset debouncers.
    std::fill(std::begin(s_debouncers), std::end(s_debouncers), 0);
}

void update(uint32_t dt) {
    const uint8_t new_mask = read_all(dt);
    s_down_mask = new_mask & ~s_held_mask;
    s_held_mask = new_mask;
}

} // namespace hw::input

