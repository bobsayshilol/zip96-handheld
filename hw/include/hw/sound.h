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
};

void init();
void update();

void play(Note note);
void stop();

namespace detail {
extern uint16_t g_current_wrap;
} // namespace detail

} // namespace hw::sound

