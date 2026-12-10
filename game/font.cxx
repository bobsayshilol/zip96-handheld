#include "font.h"
#include "font_data.h"
#include "hw/display.h"

namespace game::font {

namespace {

uint8_t get(uint8_t ch) {
    uint8_t idx = 0;

    constexpr uint8_t letters = 'z' - 'a' + 1;
    if ('a' <= ch && ch <= 'z') {
        return idx + (ch - 'a');
    } else if ('A' <= ch && ch <= 'Z') {
        return idx + (ch - 'A');
    }
    idx += letters;

    constexpr uint8_t nums = '9' - '0' + 1;
    if ('0' <= ch && ch <= '9') {
        return idx + (ch - '0');
    }
    idx += nums;

    constexpr uint8_t extras = 5;
    const uint8_t qm = idx; // save ? index
    if (ch == '?') {
        return idx + 0;
    } else if (ch == '_') {
        return idx + 1;
    } else if (ch == '-') {
        return idx + 2;
    } else if (ch == '.') {
        return idx + 3;
    } else if (ch == ':') {
        return idx + 4;
    }
    idx += extras;

    static_assert(std::size(font_small::data) == extras + letters + nums);
    //static_assert(std::size(font_big::data) == extras + letters + nums);

    return qm;
}

} // namespace

void draw_char_small(Coord pos, Colour col, char ch) {
    if (ch == ' ') return;

    namespace fnt = font_small;
    uint16_t mask = fnt::data[get(ch)];

    static_assert(fnt::width + 1 == SMALL_WIDTH);
    static_assert(fnt::height + 1 == SMALL_HEIGHT);

    for (int y = 0; y < fnt::height; y++) {
        for (int x = 0; x < fnt::width; x++) {
            // If the bit is set, write it.
            if (mask & 1) {
                Coord p;
                p.x = pos.x + x;
                p.y = pos.y + y;
                set_pixel(p, col);
            }
            // Next bit.
            mask >>= 1;
        }
    }
}

void draw_small(Coord pos, Colour col, std::string_view str) {
    // TODO: less lazy
    for (const char ch : str) {
        if (ch == '\0') break;
        draw_char_small(pos, col, ch);
        pos.x += SMALL_WIDTH;
    }
}

#if 0
void draw_char_big(hw::display::Coord pos, char ch) {
    using fnt = font_big;
    const  mask = fnt::data[get(ch)];
}
#endif

} // namespace game::font
