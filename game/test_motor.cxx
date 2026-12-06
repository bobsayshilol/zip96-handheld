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

constexpr int16_t motor_off = static_cast<uint8_t>(hw::vibrate::Strength::Off);
constexpr int16_t motor_max = static_cast<uint8_t>(hw::vibrate::Strength::Max);
int16_t s_motor_speed;

bool adjust_motor(hw::input::Mask buttons, uint32_t dt) {
    constexpr uint8_t step = 1;

    bool changed = false;
    if (is_down<hw::input::Right>(buttons)) {
        s_motor_speed = s_motor_speed + step;
        changed = true;
    } else if (is_down<hw::input::Left>(buttons)) {
        s_motor_speed = s_motor_speed - step;
        changed = true;
    }

    if (changed) {
        s_motor_speed = std::clamp<int16_t>(
            s_motor_speed,
            motor_off,
            motor_max
        );
        hw::vibrate::run(static_cast<hw::vibrate::Strength>(s_motor_speed));
    }
    return changed;
}

//

bool s_tone_on;
hw::sound::Note s_tone_note;

bool adjust_tone(hw::input::Mask buttons, uint32_t dt) {
    bool changed = false;

    // TODO
    (void)s_tone_note;

    if (changed) {
        if (s_tone_on) {
            hw::sound::play(s_tone_note);
        } else {
            hw::sound::stop();
        }
    }
    return changed;
}

//

void redraw() {
    hw::display::clear(hw::display::colours::Black);

    constexpr uint8_t spacing = 1;
    constexpr uint8_t motor_line = 6;
    constexpr uint8_t tone_line = 3;

    // Show the motor strength.
    {
        const uint8_t width = hw::display::WIDTH - 2 * spacing;
        const uint8_t width_on = width * s_motor_speed / motor_max;
        auto line = hw::display::line_data(motor_line);
        auto on_end = std::fill_n(line.begin() + spacing, width_on, hw::display::colours::Red.encode());
        std::fill_n(on_end, width - width_on, hw::display::colours::White.encode());

        if (s_selected == Selected::Motor) line[0] = hw::display::colours::Blue.encode();
    }

    // Show the tone.
    {
        const uint8_t width = hw::display::WIDTH - 2 * spacing;
        auto line = hw::display::line_data(tone_line);
        std::fill_n(line.begin() + spacing, width, hw::display::colours::White.encode());
        //line[] = hw::display::colours::Green;

        if (s_selected == Selected::Tone) line[0] = hw::display::colours::Blue.encode();
    }
}

} // namespace

void enter() {
    hw::display::clear(hw::display::colours::Black);

    // Reset all state.
    s_selected = Selected::Motor;
    s_motor_speed = motor_off;
    s_tone_note = hw::sound::Note::A4;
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
    auto const buttons = hw::input::read_all();
    if (is_down<hw::input::B>(buttons)) {
        return Scene::Menu;
    }

    bool changed = false;

    // Switch UI.
    if (is_down<hw::input::Up>(buttons)) {
        s_selected = Selected::Motor;
        changed = true;
    } else if (is_down<hw::input::Down>(buttons)) {
        s_selected = Selected::Tone;
        changed = true;
    }

    // Adjust it.
    switch (s_selected) {
        case Selected::Motor: changed |= adjust_motor(buttons, dt); break;
        case Selected::Tone: changed |= adjust_tone(buttons, dt); break;
    }

    if (changed) {
        redraw();
    }
    return Scene::TestMotor;
}

} // namespace game::test_motor

