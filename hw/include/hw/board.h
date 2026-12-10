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

} // namespace hw::board

