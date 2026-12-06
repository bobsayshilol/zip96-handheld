#include "scenes.h"

#include "hw/input.h"
#include "hw/display.h"

#include <hardware/adc.h>

namespace game::test_temp {

namespace {

#if PICO_RP2350B
constexpr uint TEMPERATURE_ADC = 8;
#error untested
#else
constexpr uint TEMPERATURE_ADC = 4;
#endif

void init_temperature() {
    // Setup temperature sensor.
    adc_init();
    adc_set_temp_sensor_enabled(true);
    adc_select_input(TEMPERATURE_ADC);
}

struct State { float voltage; float temperature; };
State read_temperature() {
    const uint16_t voltage = adc_read();
    const float ADC_Voltage = voltage * 3.3f / (1 << 12);
    const float temperature = 27 - (ADC_Voltage - 0.706f) / 0.001721f;
    return {ADC_Voltage, temperature};
}

} // namespace

void enter() {
    init_temperature();

    hw::display::clear(hw::display::colours::Black);

    for (uint8_t y = 2; y < 6; y++) {
        for (uint8_t x = 8 - y; x <= 4 + y; x++) {
            hw::display::set_pixel({x, y}, hw::display::colours::Blue);
        }
    }
}

void leave() {
    // Disable the sensor when leaving.
    adc_set_temp_sensor_enabled(false);
}

Scene update(uint32_t dt) {
    // Handle input.
    auto const buttons = hw::input::read_all();
    if (is_down<hw::input::B>(buttons)) {
        return Scene::Menu;
    }

    // Read the current state.
    const auto state = read_temperature();

    // Display it.
    // TODO
    (void)state;

    return Scene::TestTemp;
}

} // namespace game::test_temp

