#include "font.h"
#include "scenes.h"

#include "hw/input.h"
#include "hw/display.h"

#include <cstdio>
#include <hardware/adc.h>
#include <string_view>

namespace game::test_sensors {

namespace {

#if PICO_RP2350B
constexpr uint TEMPERATURE_ADC = 8;
#error untested
#else
constexpr uint BATTERY_ADC = 3;
constexpr uint TEMPERATURE_ADC = 4;
#endif

void init_sensors() {
    // Enable sensors.
    adc_init();
    adc_set_temp_sensor_enabled(true);
    adc_gpio_init(26 + BATTERY_ADC);

    // Setup RR mode.
    const uint mask =
        (uint(1) << BATTERY_ADC) |
        (uint(1) << TEMPERATURE_ADC) |
        0
    ;
    adc_set_round_robin(mask);

    // Battery first.
    adc_select_input(BATTERY_ADC);
}

char s_battery_str[32];
char s_temperature_str[32];

void read_temperature() {
    // Read both, round-robin style.
    const uint16_t adc_bat = adc_read();
    const uint16_t adc_temp = adc_read();

    // Calculate battery voltage.
    const float bat_voltage_3 = adc_bat * 3.3f / (1 << 12); // scale up reading
    const float bat_voltage = bat_voltage_3 * 3; // 1/3 resistor divider
    snprintf(s_battery_str, sizeof(s_battery_str), "Volt:%7.3f V", bat_voltage);
    printf("%s\n", s_battery_str);

    // Calculate temperature.
    const float temp_voltage = adc_temp * 3.3f / (1 << 12); // scale up reading
    const float temperature = 27 - (temp_voltage - 0.706f) / 0.001721f; // see adc.h
    snprintf(s_temperature_str, sizeof(s_temperature_str), "Temp:%7.3f C", temperature);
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
    // Setup.
    init_sensors();
    read_temperature();

    // Reset input.
    s_ticker_left.reset();
    s_ticker_right.reset();

    // Draw.
    s_scroll = 0;
    redraw();
}

void leave() {
    // Disable the sensor when leaving.
    adc_set_temp_sensor_enabled(false);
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
        read_temperature();
        redraw();
    }

    return Scene::TestTemp;
}

} // namespace game::test_sensors

