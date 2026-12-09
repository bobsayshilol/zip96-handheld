#pragma once

#include "hw/display.h"

namespace game::font {

using Coord = hw::display::Coord;
using Colour = hw::display::Colour;

void draw_char_small(Coord pos, Colour col, char ch);
void draw_char_big(Coord pos, Colour col, char ch);

} // namespace game::font
