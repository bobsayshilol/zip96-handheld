#include "hw/sound.h"
#include "hw/vibrate.h"
#include "utils/adpcm.h"
#include <hardware/gpio.h>
#include <hardware/irq.h>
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

    // TODO: deactivate this when not active to reduce power consumption: base=~80mA, hq=~150mA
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

//

namespace {

// hz = speed / (clkdiv * (wrap + 1))
constexpr uint8_t HQ_CLOCK_DIV = 2;
constexpr uint16_t HQ_FIXED_WRAP = CLOCK_SPEED / (HQ_CLOCK_DIV * HQ_SAMPLING_RATE_HZ) - 1;

struct Source {
    volatile bool playing;

    // Only mixer has access when playing, and vice-versa.
    utils::adpcm::Decoder decoder;

    // Can only be called by mixer.
    int16_t next() {
        int16_t sample = 0;
        if (playing) {
            if (decoder.finished()) {
                playing = false;
            } else {
                sample = decoder.next();
            }
        }
        return sample;
    }
};

Source s_sources[4];

Source & get_source(Voice voice) {
    const uint8_t idx = static_cast<uint8_t>(voice);
    hard_assert(idx < 4);
    return s_sources[idx];
}

void on_pwm_wrap() {
    // Mix active sources.
    int16_t sample = 0;
    for (Source & source : s_sources) {
        sample += source.next();
    }

    // Scale to wrap.
    uint32_t voltage = static_cast<int32_t>(sample) + 0x8000; // DC offset
    voltage = voltage * HQ_FIXED_WRAP / 0x10000;

    // Clear flag.
    pwm_clear_irq(speaker_slice);

    // Set value.
    pwm_set_chan_level(speaker_slice, speaker_channel, voltage);
}

} // namespace

void hq_enter() {
    // Stop anything from playing.
    for (Source & source : s_sources) {
        source.playing = false;
        source.decoder.reset(nullptr, 0);
    }

    // Setup IRQ on the pin.
    pwm_clear_irq(speaker_slice);
    pwm_set_irq_enabled(speaker_slice, true);
    irq_set_exclusive_handler(PWM_DEFAULT_IRQ_NUM(), on_pwm_wrap);
    irq_set_enabled(PWM_DEFAULT_IRQ_NUM(), true);

    // Setup clock to run at sampling rate.
    pwm_set_clkdiv_int_frac4(speaker_slice, HQ_CLOCK_DIV, 0);
    pwm_set_wrap(speaker_slice, HQ_FIXED_WRAP);

    // Silence to start.
    pwm_set_chan_level(speaker_slice, speaker_channel, 0);

    // Update vibrate.
    detail::g_current_wrap = HQ_FIXED_WRAP;
    vibrate::detail::wrap_changed();
}

void hq_leave() {
    // Deinit.
    irq_set_enabled(PWM_DEFAULT_IRQ_NUM(), false);
    pwm_set_irq_enabled(speaker_slice, false);
    irq_remove_handler(PWM_DEFAULT_IRQ_NUM(), on_pwm_wrap);

    // Revert to ordinary mode.
    init();
    vibrate::detail::wrap_changed();
}

void hq_set_playing(Voice voice, bool playing) {
    Source & source = get_source(voice);
    source.playing = playing;
}

void hq_set(Voice voice, const uint8_t * data, uint32_t sample_count) {
    Source & source = get_source(voice);
    hard_assert(!source.playing);
    source.decoder.reset(data, sample_count);
}

bool hq_debug_is_playing(Voice voice) {
    Source & source = get_source(voice);
    return source.playing;
}

} // namespace hw::sound

