#include "hw/vibrate.h"
#include "hw/sound.h"
#include <hardware/gpio.h>
#include <hardware/pwm.h>

#define ENABLE_MOTOR 1

namespace hw::vibrate {

namespace {

constexpr uint MOTOR_PIN = 4;

const int motor_slice = pwm_gpio_to_slice_num(MOTOR_PIN);
const int motor_channel = pwm_gpio_to_channel(MOTOR_PIN);

Strength s_current;

} // namespace

void init() {
    // Setup pin.
    gpio_set_function(MOTOR_PIN, GPIO_FUNC_PWM);

    // Note: sound does PWM slice setup.

    // Off by default.
    pwm_set_chan_level(motor_slice, motor_channel, 0);
}

void update() {
    // noop
}

void run(Strength strength) {
#if ENABLE_MOTOR
    // Fixed wrap, so change the duty cycle to control strength.
    const uint16_t wrap = (sound::detail::g_current_wrap * static_cast<uint32_t>(strength)) >> (8 + 1);
    pwm_set_chan_level(motor_slice, motor_channel, wrap);

    // Save value so we can adjust to slice changes.
    s_current = strength;
#endif
}

namespace detail {

void wrap_changed() {
    run(s_current);
}

} // namespace detail

} // namespace hw::vibrate

