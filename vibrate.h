#pragma once

#include <cstdint>

namespace hw::vibrate {

enum class Strength : uint8_t {
    Off = 0,
    Low = 64,
    Mid = 128,
    High = 192,
    Max = 255,
};

void init();
void update();

void run(Strength strength);
void run_for(Strength strength, uint32_t ms);
inline void stop() { run(Strength::Off); }

namespace detail {
void wrap_changed();
} // namespace detail

} // namespace hw::vibrate

