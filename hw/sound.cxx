#include "hw/sound.h"
#include "hw/vibrate.h"
#include <hardware/gpio.h>
#include <hardware/pwm.h>

// Note: quiet without batteries

namespace hw::sound {

namespace {

constexpr uint SPEAKER_PIN = 5;

#if PICO_RP2350
constexpr uint32_t CLOCK_SPEED = 150'000'000;
#elif PICO_RP2040
constexpr uint32_t CLOCK_SPEED = 125'000'000;
#endif
constexpr uint32_t CLOCK_DIV = 255;

const int speaker_slice = pwm_gpio_to_slice_num(SPEAKER_PIN);
const int speaker_channel = pwm_gpio_to_channel(SPEAKER_PIN);

} // namespace

void init() {
    // Setup pin.
    gpio_set_function(SPEAKER_PIN, GPIO_FUNC_PWM);

    // Note: slice is shared with vibrate.
    pwm_set_clkdiv_int_frac4(speaker_slice, CLOCK_DIV, 0);
    pwm_set_wrap(speaker_slice, 512);
    detail::g_current_wrap = 512;
    pwm_set_enabled(speaker_slice, true);

    // Start off silent.
    pwm_set_chan_level(speaker_slice, speaker_channel, 0);
}

void update() {
    // noop
}

void play(Note note) {
    // Work out the PWM period we need to generate a wave at the right frequency.
    // hz = speed / (clkdiv * (wrap + 1))
    const uint32_t hz = static_cast<uint32_t>(note);
    const uint16_t wrap = CLOCK_SPEED / (CLOCK_DIV * hz) - 1;

    // Square wave at frequency.
    pwm_set_wrap(speaker_slice, wrap);
    pwm_set_chan_level(speaker_slice, speaker_channel, wrap / 2);

    // Update vibrate.
    detail::g_current_wrap = wrap;
    vibrate::detail::wrap_changed();
}

void stop() {
    pwm_set_chan_level(speaker_slice, speaker_channel, 0);
}

namespace detail {
uint16_t g_current_wrap;
} // namespace detail

} // namespace hw::sound

