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
}

void set_led(bool on) {
#if defined(PICO_DEFAULT_LED_PIN)
    gpio_put(PICO_DEFAULT_LED_PIN, on);
#else
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
#endif
}

} // namespace hw::board

