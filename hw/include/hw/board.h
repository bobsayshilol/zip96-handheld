#pragma once

namespace hw::board {

void init();
void update();
void set_led(bool on);

struct SensorsState {
    float battery_voltage;
    float temperature_C;
};
void sensors_enable();
SensorsState sensors_read();
void sensors_disable();

inline constexpr unsigned voltage_to_percentage(float voltage_f) {
    // Rechargeable AA's (NiMH) have a non-linear voltage->percentage curve,
    // so try and do that mapping here.
    // Taken from https://allmultimeterguide.com/battery-voltage-checker/
    unsigned percentage = 0;
    const unsigned voltage_i = voltage_f * 100;
    if (voltage_i >= 140) {
        percentage = 99; // 2 digits max for printing
    } else if (voltage_i >= 132) {
        percentage = 90 + (voltage_i - 132) * (99 - 90) / (140-1 - 132);
    } else if (voltage_i >= 126) {
        percentage = 50 + (voltage_i - 126) * (90 - 50) / (132-1 - 126);
    } else if (voltage_i >= 120) {
        percentage = 20 + (voltage_i - 120) * (50 - 20) / (126-1 - 120);
    } else if (voltage_i >= 110) {
        percentage =  5 + (voltage_i - 110) * (20 -  5) / (120-1 - 110);
    } else if (voltage_i >=  90) {
        percentage =  0 + (voltage_i -  90) * ( 5 -  0) / (110-1 - 90);
    }
    return percentage;
}

} // namespace hw::board

