#include <cstdio>
#include <cstdlib>
#include <hardware/adc.h>
#include <hardware/gpio.h>
#include <hardware/pwm.h>
#include <hardware/watchdog.h>
#include <initializer_list>
#include <pico/stdlib.h>
#include "ws2812.pio.h"

#if defined(RASPBERRYPI_PICO2_W) || defined(RASPBERRYPI_PICO_W)
#include <pico/cyw43_arch.h>
#endif

#define WITH_MOTOR 0
#define WITH_SPEAKER 0 // quiet without batteries
#define WITH_LEDS 0 // needs batteries

constexpr uint TEMPERATURE_ADC = 4;

// Output pins.
constexpr uint MOTOR_PIN = 4;
constexpr uint SPEAKER_PIN = 5;

// Input pins.
constexpr uint A_PIN = 1;
constexpr uint B_PIN = 2;
constexpr uint UP_PIN = 14;
constexpr uint DOWN_PIN = 12;
constexpr uint LEFT_PIN = 13;
constexpr uint RIGHT_PIN = 15;

// LED strip.
constexpr uint WS2812_PIN = 7;
constexpr uint WS2812_COUNT = 96;
constexpr uint WS2812_COLS = 12;
constexpr uint WS2812_ROWS = 8;

#define MASK(x) (uint32_t(1) << (x))

int main() {
    stdio_init_all();

    // Setup debugging LED.
#if defined(PICO_DEFAULT_LED_PIN)
    // Direct access to it.
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    auto set_led = [](bool on){
        gpio_put(PICO_DEFAULT_LED_PIN, on);
    };
#else
    // Have to go through the CYW43* chip.
    const int inited = cyw43_arch_init();
    hard_assert(inited == PICO_OK);
    auto set_led = [](bool on){
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
    };
#endif

    // Setup button pins.
    constexpr uint button_pins_mask =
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

#if WITH_MOTOR
    // Drive the motor as PWM to get different rumble speeds.
    gpio_set_function(MOTOR_PIN, GPIO_FUNC_PWM);
    const int motor_slice = pwm_gpio_to_slice_num(MOTOR_PIN);
    const int motor_channel = pwm_gpio_to_channel(MOTOR_PIN);
    const int motor_wrap = 1000;
    pwm_set_wrap(motor_slice, motor_wrap);
    auto set_motor_scale = [=](uint num, uint den) {
        const uint wrap = (motor_wrap * num) / den;
        pwm_set_chan_level(motor_slice, motor_channel, wrap);
    };
    set_motor_scale(1, 2);
    pwm_set_enabled(motor_slice, true);
#else
    auto set_motor_scale = [=](uint, uint) {};
#endif

#if WITH_SPEAKER
    // TODO: get tone frequency working
    gpio_set_function(SPEAKER_PIN, GPIO_FUNC_PWM);
    const int speaker_slice = pwm_gpio_to_slice_num(SPEAKER_PIN);
    const int speaker_channel = pwm_gpio_to_channel(SPEAKER_PIN);
    pwm_set_clkdiv_int_frac(speaker_slice, 255, 0);
    auto set_speaker_tone = [=](uint num, uint den) {
        const int wrap = (500 * den) / num;
        pwm_set_wrap(speaker_slice, wrap);
        pwm_set_chan_level(speaker_slice, speaker_channel, wrap / 2);
    };
    set_speaker_tone(1, 2);
    pwm_set_enabled(speaker_slice, true);
#else
    auto set_speaker_tone = [=](uint, uint) {};
#endif

#if WITH_LEDS
    // Upload program to PIO.
    PIO led_pio;
    uint led_sm;
    uint led_offset;
    {
        const bool led_success = pio_claim_free_sm_and_add_program_for_gpio_range(&ws2812_program, &led_pio, &led_sm, &led_offset, WS2812_PIN, 1, true);
        hard_assert(led_success);
        ws2812_program_init(led_pio, led_sm, led_offset, WS2812_PIN, 800'000, false);
    }
    // Push each LED pixel state.
    // Note: loop calling this must be hot since WS2812 reset is timing based, not data length based.
    auto push_pixel = [=](uint8_t r, uint8_t g, uint8_t b) {
        const uint32_t grb = (uint32_t(g) << 24) | (uint32_t(r) << 16) | (uint32_t(b) << 8);
        pio_sm_put_blocking(led_pio, led_sm, grb);
    };
#else
    auto push_pixel = [=](uint8_t r, uint8_t g, uint8_t b) {};
#endif

    // Setup temperature sensor.
    adc_init();
    adc_set_temp_sensor_enabled(true);
    adc_select_input(TEMPERATURE_ADC);

    // Testing watchdog reboot.
    uint reset_counter = 0;

    unsigned tick = 0;
    bool led_state = false;

    while (true) {
        // Show that something's working.
        printf("tick = %u\n", tick++);

        // Pick a random time.
        const uint tmin = 100;
        const uint tmax = 500;
        const uint dt = tmin + rand() % (tmax - tmin);

        // Run for that long.
        led_state = !led_state; // toggle LED
        set_led(led_state);
        set_motor_scale(dt, tmax);
        set_speaker_tone(dt, tmax);
        sleep_ms(dt);

        // Random showings.
        printf("LEDs\n");
        for (uint i = 0; i < WS2812_COUNT; i++) {
            push_pixel(rand() & 15, rand() & 15, rand() & 15);
        }

        // Read buttons.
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

        // Log current state.
        printf("Buttons:");
        if (read_pin(A_PIN)) printf(" A");
        if (read_pin(B_PIN)) { printf(" B"); reset_counter++; } else { reset_counter = 0; }
        if (read_pin(UP_PIN)) printf(" UP");
        if (read_pin(DOWN_PIN)) printf(" DOWN");
        if (read_pin(LEFT_PIN)) printf(" LEFT");
        if (read_pin(RIGHT_PIN)) printf(" RIGHT");
        printf("\n");

        // Log temperature too.
        const int voltage = adc_read();
        const float ADC_Voltage = voltage * 3.3f / (1 << 12);
        const float temp = 27 - (ADC_Voltage - 0.706f) / 0.001721f;
        printf("%.3fV -> %.2fC\n", ADC_Voltage, temp);

        // Force flush IO.
        stdio_flush();

        if (reset_counter >= 3) {
            printf("Rebooting\n");
            stdio_flush();
            watchdog_reboot(0, 0, 500);
            sleep_ms(2000);
        }
    }

    return 0;
}
