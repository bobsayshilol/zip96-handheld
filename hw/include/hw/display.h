#pragma once

#include <cstdint>
#include <span>

namespace hw::display {

constexpr uint8_t WIDTH = 12;
constexpr uint8_t HEIGHT = 8;

struct Coord { uint8_t x, y; };
struct Colour {
    uint8_t r, g, b;

    constexpr uint32_t encode() {
        // Reduce max brightness because it's very bright.
        const uint8_t scale = 4;

        // Encode the RGB value as the LED strip expects to see it.
        const uint32_t grb =
            (uint32_t(g / scale) << 24) |
            (uint32_t(r / scale) << 16) |
            (uint32_t(b / scale) << 8)
        ;
        return grb;
    }
};

void init();
void update();

void set_pixel(Coord pos, Colour col);
void clear(Colour col);
void redraw();

std::span<uint32_t, WIDTH> line_data(uint8_t y);
std::span<uint32_t, WIDTH * HEIGHT> raw_data(); // Note: y is flipped.

} // namespace hw::display

