#pragma once

#include <cstdint>

namespace hw::input {

enum Button : uint8_t {
    A = 1 << 0,
    B = 1 << 1,
    Up = 1 << 2,
    Down = 1 << 3,
    Left = 1 << 4,
    Right = 1 << 5,
};

enum Mask : uint8_t {};

void init();
void update(uint32_t dt);

inline constexpr bool is_down(Button button) {
    extern uint8_t s_down_mask;
    return s_down_mask & static_cast<uint8_t>(button);
}

inline constexpr bool is_held(Button button) {
    extern uint8_t s_held_mask;
    return s_held_mask & static_cast<uint8_t>(button);
}

} // namespace hw::input

