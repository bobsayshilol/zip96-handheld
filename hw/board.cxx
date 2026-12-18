#include "hw/board.h"

#include <hardware/adc.h>
#include <hardware/watchdog.h>
#include <pico/stdlib.h>

#if defined(RASPBERRYPI_PICO2_W) || defined(RASPBERRYPI_PICO_W)
#include <pico/cyw43_arch.h>
#endif

// If update isn't called often then the device will reboot.
#define ENABLE_WATCHDOG 1

namespace hw::board {

namespace {

#if PICO_RP2350B
constexpr uint TEMPERATURE_ADC = 8;
#error untested
#else
constexpr uint BATTERY_ADC = 3;
constexpr uint TEMPERATURE_ADC = 4;
#endif

// Sanity check.
constexpr bool check_voltage_mapping() {
    // Check certain values.
    const struct { float voltage; unsigned percentage; } tests[] {
        {1.40f, 99},
        {1.30f, 82},
        {1.25f, 50},
        {1.20f, 20},
        {1.10f, 5},
        {1.00f, 2},
        {0.90f, 0},
    };
    for (auto [v, p] : tests) {
        if (voltage_to_percentage(v) != p) return false;
    }

    // Check it's not increasing.
    unsigned last_percentage = 100;
    for (int voltage = 150; voltage >= 0; voltage--) {
        const unsigned percentage = voltage_to_percentage(voltage);
        if (percentage > last_percentage) return false;
        last_percentage = percentage;
    }

    // Final should be 0.
    return last_percentage == 0;
}
static_assert(check_voltage_mapping());

} // namespace

void init() {
    stdio_init_all();

#if ENABLE_WATCHDOG
    // See if the last reboot was caused by the watchdog.
    if (watchdog_caused_reboot()) {
        printf("Watchdog timer rebooted\n");
    }
#endif

    // Setup debugging LED.
#if defined(PICO_DEFAULT_LED_PIN)
    // Direct access to it.
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
#else
    // Have to go through the CYW43* chip.
    const int inited = cyw43_arch_init();
    hard_assert(inited == PICO_OK);
#endif
}

void update() {
#if ENABLE_WATCHDOG
    watchdog_reboot(0, 0, 1000);
#endif

#if PICO_CYW43_ARCH_POLL
    cyw43_arch_poll();
#endif
}

void set_led(bool on) {
#if defined(PICO_DEFAULT_LED_PIN)
    gpio_put(PICO_DEFAULT_LED_PIN, on);
#else
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
#endif
}

void sensors_enable() {
    // Enable ADC.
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

SensorsState sensors_read() {
    // Read both, round-robin style.
    const uint16_t adc_bat = adc_read();
    const uint16_t adc_temp = adc_read();

    // Calculate battery voltage.
    const float bat_voltage_3 = adc_bat * 3.3f / (1 << 12); // scale up reading
    const float bat_voltage = bat_voltage_3 * 3; // 1/3 resistor divider

    // Calculate temperature.
    const float temp_voltage = adc_temp * 3.3f / (1 << 12); // scale up reading
    const float temperature = 27 - (temp_voltage - 0.706f) / 0.001721f; // see adc.h

    return {
        .battery_voltage = bat_voltage,
        .temperature_C = temperature,
    };
}

void sensors_disable() {
    adc_set_temp_sensor_enabled(false);
}

} // namespace hw::board

