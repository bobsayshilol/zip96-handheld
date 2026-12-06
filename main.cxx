#include <cstdio>
#include <cstdlib>
#include <hardware/adc.h>
#include <pico/stdio.h>
#include <pico/time.h>

#include "board.h"
#include "input.h"
#include "display.h"
#include "sound.h"
#include "vibrate.h"

namespace {

constexpr uint TEMPERATURE_ADC = 4;

void init_temperature() {
    // Setup temperature sensor.
    adc_init();
    adc_set_temp_sensor_enabled(true);
    adc_select_input(TEMPERATURE_ADC);
}

void print_temperature() {
    const uint16_t voltage = adc_read();
    const float ADC_Voltage = voltage * 3.3f / (1 << 12);
    const float temp = 27 - (ADC_Voltage - 0.706f) / 0.001721f;
    printf("%.3fV -> %.2fC\n", ADC_Voltage, temp);
}

void do_tick(hw::input::Mask buttons) {
    // Show that something's working.
    static unsigned tick = 0;
    printf("tick = %u\n", tick++);

    // Toggle debug LED.
    static bool led_state = false;
    led_state = !led_state;
    hw::board::set_led(led_state);

    // Random display update.
    {
        hw::display::Colour rgb;
        rgb.r = rand();
        rgb.g = rand();
        rgb.b = rand();
        hw::display::Coord pos;
        pos.x = rand() % hw::display::WIDTH;
        pos.y = rand() % hw::display::HEIGHT;
        hw::display::set_pixel(pos, rgb);
    }
    hw::display::submit();

    // Log current state.
    printf("Buttons:");
    if (is_down<hw::input::A>    (buttons)) printf(" A");
    if (is_down<hw::input::B>    (buttons)) printf(" B");
    if (is_down<hw::input::Up>   (buttons)) printf(" UP");
    if (is_down<hw::input::Down> (buttons)) printf(" DOWN");
    if (is_down<hw::input::Left> (buttons)) printf(" LEFT");
    if (is_down<hw::input::Right>(buttons)) printf(" RIGHT");
    printf("\n");

    // Log temperature too.
    print_temperature();

    // Force flush IO.
    stdio_flush();
}

void update(uint32_t dt) {
    // Read buttons.
    auto const buttons = hw::input::read_all();

    // Enable buzzer.
    if (is_down<hw::input::A>(buttons)) {
        hw::sound::play(hw::sound::Note::A4);
    } else if (is_down<hw::input::B>(buttons)) {
        hw::sound::stop();
    }

    // Enable motor.
    if (is_down<hw::input::Up>(buttons)) {
        hw::vibrate::run(hw::vibrate::Strength::High);
    } else if (is_down<hw::input::Down>(buttons)) {
        hw::vibrate::run(hw::vibrate::Strength::Off);
    } else if (is_down<hw::input::Left>(buttons)) {
        hw::vibrate::run(hw::vibrate::Strength::Mid);
    } else if (is_down<hw::input::Right>(buttons)) {
        hw::vibrate::run(hw::vibrate::Strength::Low);
    }

    // If the timer was hit then trigger logic update.
    static int32_t timer = 0;
    timer -= dt;
    if (timer < 0) {
        do_tick(buttons);

        // Pick a random time for next update.
        const uint32_t tmin = 100'000;
        const uint32_t tmax = 500'000;
        timer = tmin + rand() % (tmax - tmin);
    }
}

} // namespace

int main() {
    hw::board::init(); // must come first
    hw::display::init();
    hw::input::init();
    hw::sound::init();
    hw::vibrate::init();

    init_temperature();

    uint32_t last = time_us_32();
    while (true) {
        // Timer update.
        const uint32_t now = time_us_32();
        const uint32_t dt = now - last;
        last = now;

        // Do updates.
        hw::board::update();
        hw::display::update();
        hw::input::update();
        hw::sound::update();
        hw::vibrate::update();

        // Do logic.
        update(dt);
    }

    return 0;
}
