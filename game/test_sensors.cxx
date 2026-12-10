#include "font.h"
#include "scenes.h"

#include "hw/board.h"
#include "hw/input.h"
#include "hw/display.h"

#include <cstdio>

namespace game::test_sensors {

namespace {

char s_battery_str[32];
char s_temperature_str[32];

void update_sensors() {
    const auto state = hw::board::sensors_read();
    snprintf(s_battery_str, sizeof(s_battery_str), "Volt:%7.3f V", state.battery_voltage);
    printf("%s\n", s_battery_str);
    snprintf(s_temperature_str, sizeof(s_temperature_str), "Temp:%7.3f C", state.temperature_C);
    printf("%s\n", s_temperature_str);
}

//

// TODO: merge with the one in menu
class Ticker {
    static constexpr uint32_t COUNT = 50'000;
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
static Ticker s_ticker_left, s_ticker_right;

constexpr int16_t MAX_SCROLL = font::SMALL_WIDTH * (std::size(s_battery_str) - 2);
int16_t s_scroll;

void redraw() {
    hw::display::clear(hw::display::colours::Black);

    auto print_3_chars = [](std::string_view str, uint8_t y, font::Colour col) {
        const int16_t x = -s_scroll;
        font::draw_small({x, y}, col, str);
    };

    // Display temperature.
    std::string_view temperature = s_temperature_str;
    print_3_chars(temperature, 0, hw::display::colours::Red);

    // Display battery.
    std::string_view battery = s_battery_str;
    print_3_chars(battery, 4, hw::display::colours::Green);
}

} // namespace

void enter() {
    // Enable sensor reading.
    hw::board::sensors_enable();
    update_sensors();

    // Reset input.
    s_ticker_left.reset();
    s_ticker_right.reset();

    // Draw.
    s_scroll = 0;
    redraw();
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

    if (is_held(hw::input::Left)) {
        if (s_ticker_left.tick(dt)) {
            s_scroll--;
            if (s_scroll < 0) s_scroll = 0;
            redraw();
        }
    } else {
        s_ticker_left.reset();
    }
    if (is_held(hw::input::Right)) {
        if (s_ticker_right.tick(dt)) {
            s_scroll++;
            if (s_scroll >= MAX_SCROLL) s_scroll = MAX_SCROLL;
            redraw();
        }
    } else {
        s_ticker_right.reset();
    }

    if (is_down(hw::input::A)) {
        update_sensors();
        redraw();
    }

    return Scene::TestTemp;
}

} // namespace game::test_sensors

