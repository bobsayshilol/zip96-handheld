#include "font.h"
#include "scenes.h"

#include "hw/board.h"
#include "hw/input.h"
#include "hw/display.h"

#include <cstdio>

namespace game::battery {

namespace {

void update_and_draw() {
    const auto state = hw::board::sensors_read();

    // Assume all 3 batteries are the same charge.
    const float per_cell = state.battery_voltage / 3;
    const unsigned percentage = hw::board::voltage_to_percentage(per_cell);
    printf("%.3f V -> %u%%\n", per_cell, percentage);

    //

    hw::display::clear(hw::display::colours::Black);

    hw::display::Colour col;
    col.g = percentage * 2;
    col.r = (100 - percentage) * 2;
    col.b = 0;

    // Text form, 2 digits.
    char str[4];
    snprintf(str, sizeof(str), "%02u", percentage);
    const uint8_t centered_x = (hw::display::WIDTH - font::SMALL_WIDTH * 2) / 2;
    font::draw_small({centered_x, 0}, col, str);

    // Battery case.
    for (uint8_t x = 3; x < 8; x++) {
        hw::display::set_pixel({x, 4}, hw::display::colours::Grey);
        hw::display::set_pixel({x, 7}, hw::display::colours::Grey);
    }
    for (uint8_t x : {3, 8}) {
        hw::display::set_pixel({x, 5}, hw::display::colours::Grey);
        hw::display::set_pixel({x, 6}, hw::display::colours::Grey);
    }

    // Power bar.
    const uint8_t power = percentage / 20;
    for (uint8_t x = 4; x < 4 + power; x++) {
        hw::display::set_pixel({x, 5}, col);
        hw::display::set_pixel({x, 6}, col);
    }
}

// TODO: merge with the one in menu
class Ticker {
    static constexpr uint32_t COUNT = 1'000'000;
    uint32_t ticker = 0;
public:
    void reset() { ticker = 0; }
    bool tick(uint32_t dt) {
        ticker += dt;
        if (ticker > COUNT) {
            ticker -= COUNT;
            return true;
        }
        return false;
    }
};
static Ticker s_ticker;

} // namespace

void enter() {
    // Enable sensor reading.
    hw::board::sensors_enable();

    // Reset timer.
    s_ticker.reset();

    // Draw.
    update_and_draw();
}

void leave() {
    // Disable the sensor when leaving.
    hw::board::sensors_disable();
}

Scene update(uint32_t dt) {
    // Handle input.
    if (is_down(hw::input::B)) {
        return Scene::Menu;
    }

    if (s_ticker.tick(dt)) {
        update_and_draw();
    }

    return Scene::Battery;
}

} // namespace game::battery

