#include "hw/sound.h"
#include "hw/vibrate.h"
#include "utils/adpcm.h"
#include <hardware/gpio.h>
#include <hardware/irq.h>
#include <hardware/pwm.h>

#include <limits>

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

class RawData {
    const int16_t * m_data;
    uint32_t m_size = 0;
    uint32_t m_offset = 0;

public:
    void reset(const int16_t * data, uint32_t num_samples) {
        m_data = data;
        m_size = num_samples;
        restart();
    }

    void restart() {
        m_offset = 0;
    }

    int16_t next() {
        const uint32_t idx = m_offset++;
        return m_data[idx];
    }

    bool finished() const {
        return m_size == m_offset;
    }
};

struct Source {
    volatile VoiceState playing;

    // Only mixer has access when playing, and vice-versa.
    bool is_adpcm;
    utils::adpcm::Decoder decoder;
    RawData raw;

    // Can only be called by mixer.
    int16_t next() {
        int16_t sample = 0;
        const VoiceState state = playing;
        if (state != VoiceState::Paused) {
            if (is_adpcm) {
                sample = next_impl(state, decoder);
            } else {
                sample = next_impl(state, raw);
            }
        }
        return sample;
    }

    template <typename T>
    int16_t next_impl(VoiceState state, T & impl) {
        if (impl.finished()) [[unlikely]] {
            if (state == VoiceState::Repeat) {
                impl.restart();
            } else {
                playing = VoiceState::Paused;
                return 0;
            }
        }
        return impl.next();
    }

    void reset() {
        playing = VoiceState::Paused;
        is_adpcm = true;
        decoder.reset(nullptr, 0);
        raw.reset(nullptr, 0);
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
    int32_t sample = 0;
    for (Source & source : s_sources) {
        sample += source.next();
    }
    sample = std::clamp<int32_t>(
        sample,
        std::numeric_limits<int16_t>::min(),
        std::numeric_limits<int16_t>::max()
    );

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
        source.reset();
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

void hq_set_playing(Voice voice, VoiceState play) {
    Source & source = get_source(voice);
    source.playing = play;
}

void hq_set_adpcm(Voice voice, const uint8_t * data, uint32_t sample_count) {
    Source & source = get_source(voice);
    hard_assert(source.playing == VoiceState::Paused);
    source.decoder.reset(data, sample_count);
    source.is_adpcm = true;
}

void hq_set_raw(Voice voice, const int16_t * data, uint32_t sample_count) {
    Source & source = get_source(voice);
    hard_assert(source.playing == VoiceState::Paused);
    source.raw.reset(data, sample_count);
    source.is_adpcm = false;
}

bool hq_debug_is_playing(Voice voice) {
    Source & source = get_source(voice);
    return source.playing != VoiceState::Paused;
}

} // namespace hw::sound

