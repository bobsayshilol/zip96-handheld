#pragma once

#include <cstdint>

namespace hw::sound {

enum class Note : uint32_t {
    A4 = 440,
    As4 = 466,
    B4 = 494,
    C5 = 523,
    Cs5 = 554,
    D5 = 587,
    Ds5 = 622,
    E5 = 659,
    F5 = 698,
    Fs5 = 740,
    G5 = 784,
    Gs5 = 831,
    A5 = 880,
    As5 = 932,
    B5 = 988,
    C6 = 1047,
};

void init();
void update();

void play(Note note);
void stop();

namespace detail {
extern uint16_t g_current_wrap;
} // namespace detail

//

constexpr uint32_t HQ_SAMPLING_RATE_HZ = 32'000;

// Switch to high quality mode.
// Cannot be used with ordinary mode above.
void hq_enter();
void hq_leave();

enum class Voice : uint8_t {
    v0 = 0,
    v1 = 1,
    v2 = 2,
    v3 = 3,
};

enum class VoiceState : uint8_t { Paused, Playing, Repeat, };
void hq_set_playing(Voice voice, VoiceState play);

// Set the data for a voice (must be paused).
void hq_set_adpcm(Voice voice, const uint8_t * data, uint32_t num_samples);
void hq_set_raw(Voice voice, const int16_t * data, uint32_t sample_count);

// TODO: for debugging
bool hq_debug_is_playing(Voice voice);

} // namespace hw::sound

