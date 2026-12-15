#include "font.h"
#include "scenes.h"

#include "hw/input.h"
#include "hw/display.h"
#include "hw/sound.h"

#include "utils/ticker.h"

#include "apple_data.h"
#include "sound_apple.h"

namespace game::apple {

namespace {

uint32_t s_frame;

bool advance() {
    ++s_frame;
    return s_frame < apple_data::num_frames;
}

void draw() {
    using namespace hw::display;

    const auto & data = apple_data::frame_data[s_frame];
    const auto raw = hw::display::raw_data();
    for (uint8_t idx = 0; idx < WIDTH * HEIGHT; idx++) {
        const uint8_t bit = idx & 31;
        const uint8_t chunk = idx / 32;
        const bool enabled = data.data[chunk] & (uint32_t{1} << bit);
        const Colour col = enabled ? colours::White : colours::Black;
        raw[idx] = col.encode();
    }
}

// Original video is 30fps.
utils::Ticker<1'000'000 / 30> s_new_frame;

} // namespace

void enter() {
    hw::sound::hq_enter();
    s_new_frame.reset();
    s_frame = 0;

    // Draw and start playing.
    draw();
    hw::sound::hq_set_adpcm(hw::sound::Voice::v0, sound_apple::data, sound_apple::num_samples);
    hw::sound::hq_set_playing(hw::sound::Voice::v0, hw::sound::VoiceState::Playing);
}

void leave() {
    hw::sound::hq_leave();
}

Scene update(uint32_t dt) {
    // Handle input.
    if (is_down(hw::input::B)) {
        return Scene::Menu;
    } else if (is_down(hw::input::A)) {
        //s_paused = !s_paused;
    }

    // Draw at a consistent rate.
    if (s_new_frame.tick(dt)) {
        if (!advance()) {
            return Scene::Menu;
        }
        draw();
    }

    return Scene::BadApple;
}

} // namespace game::apple

