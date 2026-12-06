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

void redraw() {
    hw::display::clear(hw::display::colours::Black);

    // TODO: something better than this
    constexpr uint8_t spacing = 1;
    const uint8_t x = spacing + (hw::display::WIDTH - 2 * spacing) * s_next / next_scenes.size();
    for (uint8_t y = 3; y <= 6; y++) {
        hw::display::set_pixel({x, 5}, hw::display::colours::Green);
    }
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
    auto const buttons = hw::input::read_all();
    if (is_down<hw::input::A>(buttons)) {
        return next_scenes[s_next];
    }

    // TODO: need an is_pressed<>() too
    if (is_down<hw::input::Left>(buttons)) {
        if (s_next == 0) s_next = next_scenes.size();
        s_next = s_next - 1;
        redraw();
    } else if (is_down<hw::input::Right>(buttons)) {
        s_next = s_next + 1;
        if (s_next == next_scenes.size()) s_next = 0;
        redraw();
    }

    return Scene::Menu;
}

} // namespace game::menu

