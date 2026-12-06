#include "vibrate.h"
#include <hardware/gpio.h>
#include <hardware/pwm.h>

#define ENABLE_MOTOR 1

namespace hw::vibrate {

namespace {

constexpr uint MOTOR_PIN = 4;

constexpr uint16_t MOTOR_WRAP = 0xFFFF;

const int motor_slice = pwm_gpio_to_slice_num(MOTOR_PIN);
const int motor_channel = pwm_gpio_to_channel(MOTOR_PIN);

} // namespace

void init() {
    // Setup pin.
    gpio_set_function(MOTOR_PIN, GPIO_FUNC_PWM);
    pwm_set_clkdiv_int_frac4(motor_slice, 255, 0);
    pwm_set_wrap(motor_slice, MOTOR_WRAP);

    // Note: slice is shared with sound so can't disable it.
    pwm_set_enabled(motor_slice, true);

    // Off by default.
    pwm_set_chan_level(motor_slice, motor_channel, 0);
}

void update() {
    // noop
}

void run(Strength strength) {
#if ENABLE_MOTOR
    // Fixed wrap, so change the duty cycle to control strength.
    // Note: even with a wrap of 0xFFFF you still get full speed at 0x400.
    const uint16_t wrap = static_cast<uint16_t>(strength) << 2;
    pwm_set_chan_level(motor_slice, motor_channel, wrap);
#endif
}

} // namespace hw::vibrate

