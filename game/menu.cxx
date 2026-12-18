#include "scenes.h"
#include "font.h"

#include "hw/sound.h"
#include "hw/input.h"
#include "hw/display.h"

#include "utils/ticker.h"

#include <array>
#include <string_view>

#if ENABLE_MUSIC_DEMO
#include "adpcm0.h"
#include "adpcm1.h"
#endif

namespace game::menu {

namespace {

constexpr bool can_visit(Scene s) {
    bool can = false;
    switch (s) {
        case Scene::Menu:           can = false;                break;
        case Scene::Splash:         can = false;                break;
        case Scene::TestMotor:      can = true;                 break;
        case Scene::TestTemp:       can = true;                 break;
        case Scene::Battery:        can = true;                 break;
        case Scene::Sequencer:      can = ENABLE_SEQUENCER;     break;
        case Scene::BadApple:       can = ENABLE_BAD_APPLE;     break;
        case Scene::StreamViewer:   can = ENABLE_STREAM_VIEWER; break;
    }
    return can;
}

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

bool s_active0 = false;
bool s_active1 = false;

utils::Ticker<150'000> s_ticker;
uint16_t s_scroll;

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
        if (s_scroll >= scroll_len) s_scroll = 0;
        const int16_t x = static_cast<int16_t>(hw::display::WIDTH) - s_scroll;
        font::draw_small({x, 4}, hw::display::colours::Red, name);
    }

    if (s_active0) hw::display::set_pixel({3, 0}, hw::display::colours::Red);
    if (s_active1) hw::display::set_pixel({8, 0}, hw::display::colours::Red);
}

} // namespace

void enter() {
    hw::display::clear(hw::display::colours::Black);

    s_next = 0;
    s_ticker.reset();
    s_scroll = 0;
    redraw();

#if ENABLE_MUSIC_DEMO
    hw::sound::hq_enter();
#endif
}

void leave() {
#if ENABLE_MUSIC_DEMO
    hw::sound::hq_leave();
#endif
}

Scene update(uint32_t dt) {
    // Handle input.
    if (is_down(hw::input::A)) {
        return next_scenes[s_next];
    }

    if (is_down(hw::input::Left)) {
        if (s_next == 0) s_next = next_scenes.size();
        s_next = s_next - 1;
        s_ticker.reset();
        s_scroll = 0;
        redraw();
    } else if (is_down(hw::input::Right)) {
        s_next = s_next + 1;
        if (s_next == next_scenes.size()) s_next = 0;
        s_ticker.reset();
        s_scroll = 0;
        redraw();
    }

#if ENABLE_MUSIC_DEMO
    if (is_down(hw::input::Down)) {
        hq_set_playing(hw::sound::Voice::v0, hw::sound::VoiceState::Paused);
        hq_set_adpcm(hw::sound::Voice::v0, adpcm0::data, adpcm0::num_samples);
        hq_set_playing(hw::sound::Voice::v0, hw::sound::VoiceState::Playing);
    }
    if (is_down(hw::input::Up)) {
        hq_set_playing(hw::sound::Voice::v1, hw::sound::VoiceState::Paused);
        hq_set_adpcm(hw::sound::Voice::v1, adpcm1::data, adpcm1::num_samples);
        hq_set_playing(hw::sound::Voice::v1, hw::sound::VoiceState::Playing);
    }
    if (is_down(hw::input::B)) {
        hq_set_playing(hw::sound::Voice::v0, hw::sound::VoiceState::Paused);
        hq_set_playing(hw::sound::Voice::v1, hw::sound::VoiceState::Paused);
    }

    const bool playing0 = hq_debug_is_playing(hw::sound::Voice::v0);
    const bool playing1 = hq_debug_is_playing(hw::sound::Voice::v1);
    if (s_active0 != playing0 || s_active1 != playing1) {
        s_active0 = playing0;
        s_active1 = playing1;
        redraw();
    }
#endif

    // Scroll the ticker.
    if (s_ticker.tick(dt)) {
        s_scroll++;
        redraw();
    }

    return Scene::Menu;
}

} // namespace game::menu

