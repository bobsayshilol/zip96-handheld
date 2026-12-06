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
void update();

Mask read_all();

template <Button button>
inline bool is_down(Mask all) {
    return static_cast<uint8_t>(all) & static_cast<uint8_t>(button);
}

} // namespace hw::input

