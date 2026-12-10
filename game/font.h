#pragma once

#include "hw/display.h"
#include <string_view>

namespace game::font {

using Coord = hw::display::Coord;
using Colour = hw::display::Colour;

constexpr uint8_t SMALL_WIDTH = 4; // includes padding
constexpr uint8_t SMALL_HEIGHT = 4; // includes padding
void draw_char_small(Coord pos, Colour col, char ch);
void draw_small(Coord pos, Colour col, std::string_view str);

// TODO
void draw_char_big(Coord pos, Colour col, char ch);

} // namespace game::font
