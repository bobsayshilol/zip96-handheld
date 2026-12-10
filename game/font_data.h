#pragma once

#include <cstdint>

namespace game::font {

template <int Bits, typename T>
inline constexpr T swap(T v) {
    T swapped = 0;
    for (int j = 0; j < Bits; j++) {
        swapped |= ((v >> j) & 1) << (Bits - j - 1);
    }
    return swapped;
}

namespace font_small {

inline constexpr uint8_t width = 3;
inline constexpr uint8_t height = 3;

inline constexpr uint16_t _s(uint16_t a, uint16_t b, uint16_t c) {
    uint16_t m = 0;
    m |= swap<3>(a) << 0;
    m |= swap<3>(b) << 3;
    m |= swap<3>(c) << 6;
    return m;
}

inline constexpr uint16_t data[] = {
    _s( // A
        0b010,
        0b101,
        0b101
    ),
    _s( // B
        0b110,
        0b111,
        0b110
    ),
    _s( // C
        0b111,
        0b100,
        0b111
    ),
    _s( // D
        0b110,
        0b101,
        0b110
    ),
    _s( // E
        0b111,
        0b110,
        0b111
    ),
    _s( // F
        0b111,
        0b110,
        0b100
    ),
    _s( // G
        0b110,
        0b101,
        0b111
    ),
    _s( // H
        0b101,
        0b111,
        0b101
    ),
    _s( // I
        0b111,
        0b010,
        0b111
    ),
    _s( // J
        0b111,
        0b010,
        0b110
    ),
    _s( // K
        0b101,
        0b110,
        0b101
    ),
    _s( // L
        0b100,
        0b100,
        0b111
    ),
    _s( // M
        0b111,
        0b111,
        0b101
    ),
    _s( // N
        0b110,
        0b101,
        0b101
    ),
    _s( // O
        0b111,
        0b101,
        0b111
    ),
    _s( // P
        0b111,
        0b111,
        0b100
    ),
    _s( // Q
        0b010,
        0b101,
        0b011
    ),
    _s( // R
        0b110,
        0b111,
        0b101
    ),
    _s( // S
        0b011,
        0b010,
        0b110
    ),
    _s( // T
        0b111,
        0b010,
        0b010
    ),
    _s( // U
        0b101,
        0b101,
        0b111
    ),
    _s( // V
        0b101,
        0b101,
        0b010
    ),
    _s( // W
        0b101,
        0b111,
        0b111
    ),
    _s( // X
        0b101,
        0b010,
        0b101
    ),
    _s( // Y
        0b101,
        0b010,
        0b010
    ),
    _s( // Z
        0b110,
        0b010,
        0b011
    ),

    _s( // 0
        0b111,
        0b101,
        0b111
    ),
    _s( // 1
        0b110,
        0b010,
        0b111
    ),
    _s( // 2
        0b110,
        0b010,
        0b011
    ),
    _s( // 3
        0b110,
        0b011,
        0b110
    ),
    _s( // 4
        0b101,
        0b111,
        0b001
    ),
    _s( // 5
        0b011,
        0b010,
        0b110
    ),
    _s( // 6
        0b100,
        0b111,
        0b111
    ),
    _s( // 7
        0b111,
        0b001,
        0b001
    ),
    _s( // 8
        0b111,
        0b111,
        0b111
    ),
    _s( // 9
        0b111,
        0b111,
        0b001
    ),

    _s( // ?
        0b111,
        0b011,
        0b010
    ),
    _s( // _
        0b000,
        0b000,
        0b111
    ),
    _s( // -
        0b000,
        0b010,
        0b000
    ),
    _s( // .
        0b000,
        0b000,
        0b010
    ),
    _s( // :
        0b000,
        0b010,
        0b010
    ),
};

} // namespace font_small

} // namespace game::font
