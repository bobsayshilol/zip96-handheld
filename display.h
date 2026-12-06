#pragma once

#include <cstdint>

namespace hw::display {

constexpr uint8_t WIDTH = 12;
constexpr uint8_t HEIGHT = 8;

struct Coord { uint8_t x, y; };
struct Colour { uint8_t r, g, b; };

void init();
void update();

void set_pixel(Coord pos, Colour col);
void submit();

} // namespace hw::display

