#pragma once

#include <cstdint>

namespace hw::sound {

enum class Note : uint32_t {
    A4 = 440,
};

void init();
void update();

void play(Note note);
void stop();

} // namespace hw::sound

