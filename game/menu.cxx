#include "scenes.h"

#include "hw/input.h"
#include "hw/display.h"

#include <array>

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

uint8_t s_next;

//

DEFINE_IMAGE(left_arrow, 3, 5,
    Black, Black, Green,
    Black, Green, Green,
    Green, Green, Green,
    Black, Green, Green,
    Black, Black, Green,
);
DEFINE_IMAGE(right_arrow, 3, 5,
    Green, Black, Black,
    Green, Green, Black,
    Green, Green, Green,
    Green, Green, Black,
    Green, Black, Black,
);

//

void redraw() {
    hw::display::clear(hw::display::colours::Black);

    // TODO: something better than this
    constexpr uint8_t spacing = 3;
    const uint8_t x = spacing + (hw::display::WIDTH - 2 * spacing) * s_next / next_scenes.size();
    for (uint8_t y = 3; y < 6; y++) {
        hw::display::set_pixel({x, y}, hw::display::colours::Blue);
    }

    hw::display::draw_image<left_arrow> ({0, 2}); static_assert(left_arrow::width  == spacing);
    hw::display::draw_image<right_arrow>({9, 2}); static_assert(right_arrow::width == spacing);
}

} // namespace

void enter() {
    hw::display::clear(hw::display::colours::Black);

    s_next = 0;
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
        redraw();
    } else if (is_down(hw::input::Right)) {
        s_next = s_next + 1;
        if (s_next == next_scenes.size()) s_next = 0;
        redraw();
    }

    return Scene::Menu;
}

} // namespace game::menu

