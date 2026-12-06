#pragma once

#include <cstdint>
#include <span>

namespace hw::display {

constexpr uint8_t WIDTH = 12;
constexpr uint8_t HEIGHT = 8;

struct Coord { uint8_t x, y; };
struct Colour {
    uint8_t r, g, b;

    // Reduce max brightness because it's very bright.
    static inline constexpr uint8_t scale = 4;

    constexpr uint32_t encode() const {

        // Encode the RGB value as the LED strip expects to see it.
        const uint32_t grb =
            (uint32_t(g / scale) << 24) |
            (uint32_t(r / scale) << 16) |
            (uint32_t(b / scale) << 8)
        ;
        return grb;
    }

    constexpr void decode(uint32_t grb) {
        g = uint8_t(grb >> 24) * scale;
        r = uint8_t(grb >> 16) * scale;
        b = uint8_t(grb >> 8) * scale;
    }
};

namespace colours {
constexpr Colour Black{0, 0, 0};
constexpr Colour White{255, 255, 255};
constexpr Colour Red{255, 0, 0};
constexpr Colour Green{0, 255,0};
constexpr Colour Blue{0, 0, 255};
} // namespace colours

void init();
void update();

void set_pixel(Coord pos, Colour col);
void clear(Colour col);
void redraw();

std::span<uint32_t, WIDTH> line_data(uint8_t y);
std::span<uint32_t, WIDTH * HEIGHT> raw_data(); // Note: y is flipped.

} // namespace hw::display

