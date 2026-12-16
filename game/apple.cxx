#include "font.h"
#include "scenes.h"

#include "hw/input.h"
#include "hw/display.h"
#include "hw/sound.h"

#include "utils/ticker.h"

#if ENABLE_BAD_APPLE
#include "apple_data.h"
#include "sound_apple.h"
#endif

namespace game::apple {

#if ENABLE_BAD_APPLE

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
        // Each LED gets 2 bits.
        const uint8_t bit_start = idx & 15;
        const uint8_t chunk = idx / 16;
        const uint8_t strength = (data.data[chunk] >> (2 * bit_start)) & 3;
        Colour col = colours::Black;
        switch (strength) {
            case 0: col = {0, 0, 0}; break;
            case 1: col = {90, 90, 90}; break;
            case 2: col = {180, 180, 180}; break;
            case 3: col = {255, 255, 255}; break;
        }
        raw[idx] = col.encode();
    }
}

// Original video is 30fps.
utils::Ticker<1'000'000 / 30> s_new_frame;

} // namespace

#endif

void enter() {
#if ENABLE_BAD_APPLE
    hw::sound::hq_enter();
    s_new_frame.reset();
    s_frame = 0;

    // Draw and start playing.
    draw();
    hw::sound::hq_set_adpcm(hw::sound::Voice::v0, sound_apple::data, sound_apple::num_samples);
    hw::sound::hq_set_playing(hw::sound::Voice::v0, hw::sound::VoiceState::Playing);
#endif
}

void leave() {
#if ENABLE_BAD_APPLE
    hw::sound::hq_leave();
#endif
}

Scene update(uint32_t dt) {
#if ENABLE_BAD_APPLE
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
#else
    return Scene::Menu;
#endif
}

} // namespace game::apple

