#include "scenes.h"
#include "font.h"

#include "hw/sound.h"
#include "hw/vibrate.h"
#include "hw/input.h"
#include "hw/display.h"

#include <array>
#include <string_view>

namespace game::menu {

namespace {

constexpr bool can_visit(Scene s) { return s != Scene::Menu; }

constexpr uint8_t num_available_scenes = []{
    uint8_t i = 0;
#define X(e, n) if (can_visit(Scene::e)) i++;
FOR_ALL_SCENES(X)
#undef X
    return i;
}();

constexpr auto next_scenes = []{
    std::array<Scene, num_available_scenes> array;
    Scene * ptr = array.data();
#define X(e, n) if (can_visit(Scene::e)) *ptr++ = Scene::e;
FOR_ALL_SCENES(X)
#undef X
    return array;
}();

constexpr auto scene_names = []{
    std::array<std::string_view, num_available_scenes> array;
    std::string_view * ptr = array.data();
#define X(e, n) if (can_visit(Scene::e)) *ptr++ = #n;
FOR_ALL_SCENES(X)
#undef X
    return array;
}();

uint8_t s_next;

//

DEFINE_IMAGE(left_arrow, 2, 3,
    Black, Green,
    Green, Black,
    Black, Green,
);
DEFINE_IMAGE(right_arrow, 2, 3,
    Green, Black,
    Black, Green,
    Green, Black,
);

//

struct Ticker {
    static constexpr uint32_t COUNT = 150'000;
    uint32_t ticker = 0;
    uint16_t offset = 0;
};
static Ticker s_ticker;

void redraw() {
    hw::display::clear(hw::display::colours::Black);

    // TODO: something better than this
    constexpr uint8_t spacing = 3;
    constexpr uint8_t width = hw::display::WIDTH - 2 * spacing;
    static_assert(next_scenes.size() <= width);
    const uint8_t x = spacing + s_next;
    hw::display::set_pixel({x, 1}, hw::display::colours::Blue);

    hw::display::draw_image<left_arrow> ({ 0, 0}); static_assert(left_arrow::width  < spacing);
    hw::display::draw_image<right_arrow>({10, 0}); static_assert(right_arrow::width < spacing);

    {
        const std::string_view name = scene_names[s_next];
        const uint16_t scroll_len = font::SMALL_WIDTH * (name.size() + 3); // space for 3 extra spaces on screen
        if (s_ticker.offset >= scroll_len) s_ticker.offset = 0;
        const int16_t x = static_cast<int16_t>(hw::display::WIDTH) - s_ticker.offset;
        font::draw_small({x, 4}, hw::display::colours::Red, name);
    }
}

} // namespace

void enter() {
    hw::display::clear(hw::display::colours::Black);

    s_next = 0;
    s_ticker = {};
    redraw();
}

void leave() {
}

Scene update(uint32_t dt) {
    // Handle input.
    if (is_down(hw::input::A)) {
        return next_scenes[s_next];
    }

    if (is_down(hw::input::Left)) {
        if (s_next == 0) s_next = next_scenes.size();
        s_next = s_next - 1;
        s_ticker = {};
        redraw();
    } else if (is_down(hw::input::Right)) {
        s_next = s_next + 1;
        if (s_next == next_scenes.size()) s_next = 0;
        s_ticker = {};
        redraw();
    }

    // Scroll the ticker.
    s_ticker.ticker += dt;
    if (s_ticker.ticker > s_ticker.COUNT) {
        s_ticker.ticker -= s_ticker.COUNT;
        s_ticker.offset++;
        redraw();
    }

    return Scene::Menu;
}

} // namespace game::menu

