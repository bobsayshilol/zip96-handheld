#include "scenes.h"

#include "hw/input.h"
#include "hw/display.h"
#include "hw/sound.h"
#include "hw/vibrate.h"

#include <algorithm>

namespace game::test_motor {

namespace {

enum class Selected { Motor, Tone, } s_selected;

//

// Scaled to allow scrolling.
constexpr uint32_t motor_shift = 8;
constexpr uint32_t motor_off = static_cast<uint32_t>(hw::vibrate::Strength::Off) << motor_shift;
constexpr uint32_t motor_max = static_cast<uint32_t>(hw::vibrate::Strength::Max) << motor_shift;
uint32_t s_motor_speed_scaled;
bool s_motor_on;

bool adjust_motor(uint32_t dt) {
    constexpr uint8_t step = 1;

    bool changed = false;
    if (is_held(hw::input::Right)) {
        if (s_motor_speed_scaled + step <= motor_max) s_motor_speed_scaled += step;
        changed = true;
    } else if (is_held(hw::input::Left)) {
        if (s_motor_speed_scaled >= motor_off + step) s_motor_speed_scaled -= step;
        changed = true;
    }

    if (is_down(hw::input::A)) {
        s_motor_on = !s_motor_on;
        changed = true;
    }

    if (changed) {
        if (s_motor_on) {
            const uint8_t strength = s_motor_speed_scaled >> motor_shift;
            hw::vibrate::run(static_cast<hw::vibrate::Strength>(strength));
        } else {
            hw::vibrate::stop();
        }
    }
    return changed;
}

//

bool s_tone_on;
uint8_t s_tone_note_idx;
constexpr hw::sound::Note notes[] {
    hw::sound::Note::A4,
    hw::sound::Note::B4,
    hw::sound::Note::C5,
    hw::sound::Note::D5,
    hw::sound::Note::E5,
    hw::sound::Note::F5,
    hw::sound::Note::G5,
    hw::sound::Note::A5,
};

bool adjust_tone(uint32_t dt) {
    bool changed = false;
    if (is_down(hw::input::Right)) {
        s_tone_note_idx++;
        if (s_tone_note_idx == std::size(notes)) s_tone_note_idx = 0;
        changed = true;
    } else if (is_down(hw::input::Left)) {
        if (s_tone_note_idx == 0) s_tone_note_idx = std::size(notes);
        s_tone_note_idx--;
        changed = true;
    }

    if (is_down(hw::input::A)) {
        s_tone_on = !s_tone_on;
        changed = true;
    }

    if (changed) {
        if (s_tone_on) {
            hw::sound::play(notes[s_tone_note_idx]);
        } else {
            hw::sound::stop();
        }
    }
    return changed;
}

//

void redraw() {
    hw::display::clear(hw::display::colours::Black);

    constexpr uint8_t motor_line = 2;
    constexpr uint8_t tone_line = 5;

    auto colour = [](bool on) { return on ? hw::display::colours::Green : hw::display::colours::Red; };

    // Show the motor strength.
    {
        constexpr uint8_t spacing = 1;
        constexpr uint8_t width = hw::display::WIDTH - 2 * spacing;
        const uint8_t width_on = width * (s_motor_speed_scaled - motor_off) / motor_max;
        auto line = hw::display::line_data(motor_line);
        auto on_end = std::fill_n(line.begin() + spacing, width_on, colour(s_motor_on).encode());
        std::fill_n(on_end, width - width_on, hw::display::colours::White.encode());

        if (s_selected == Selected::Motor) line[0] = hw::display::colours::Blue.encode();
    }

    // Show the tone.
    {
        constexpr uint8_t spacing = 2;
        constexpr uint8_t width = hw::display::WIDTH - 2 * spacing;
        static_assert(width == std::size(notes));
        auto line = hw::display::line_data(tone_line);
        std::fill_n(line.begin() + spacing, width, hw::display::colours::White.encode());
        line[spacing + s_tone_note_idx] = colour(s_tone_on).encode();

        if (s_selected == Selected::Tone) line[0] = hw::display::colours::Blue.encode();
    }
}

} // namespace

void enter() {
    hw::display::clear(hw::display::colours::Black);

    // Reset all state.
    s_selected = Selected::Motor;
    s_motor_speed_scaled = motor_off;
    s_motor_on = false;
    s_tone_note_idx = 0;
    s_tone_on = false;

    redraw();
}

void leave() {
    // Silence anything we may have left active.
    hw::sound::stop();
    hw::vibrate::stop();
}

Scene update(uint32_t dt) {
    // Handle input.
    if (is_down(hw::input::B)) {
        return Scene::Menu;
    }

    bool changed = false;

    // Switch UI.
    if (is_down(hw::input::Up)) {
        s_selected = Selected::Motor;
        changed = true;
    } else if (is_down(hw::input::Down)) {
        s_selected = Selected::Tone;
        changed = true;
    }

    // Adjust it.
    switch (s_selected) {
        case Selected::Motor: changed |= adjust_motor(dt); break;
        case Selected::Tone: changed |= adjust_tone(dt); break;
    }

    if (changed) {
        redraw();
    }
    return Scene::TestMotor;
}

} // namespace game::test_motor

