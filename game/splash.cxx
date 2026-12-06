#include "scenes.h"

#include "hw/board.h"
#include "hw/display.h"
#include "scenes.h"
#include <bitset> // TODO: this brings in a lot of stdlib stuff (exceptions, aborts, logging, etc...)

namespace game::splash {

namespace {

constexpr uint32_t TICK_EVERY = 20'000;
uint32_t s_ticker_us = 0;

// In fills the grid, Out clears it.
enum class Fade { In, Out, Done } s_fade;

uint8_t s_pos_x, s_pos_y;
enum class Dir { Up, Down, Left, Right } s_dir;
std::bitset<hw::display::WIDTH * hw::display::HEIGHT> s_hit;

void tick_in() {
    using namespace hw::display;

    auto idx = [] { return s_pos_x + s_pos_y * WIDTH; };

    // Draw current position.
    Colour col;
    col.r = (WIDTH - 1 - s_pos_x) * 255 / WIDTH;
    col.g = (HEIGHT - 1 - s_pos_y) * 255 / HEIGHT;
    col.b = (s_pos_x + s_pos_y) * 255 / (WIDTH + HEIGHT);
    set_pixel({s_pos_x, s_pos_y}, col);
    redraw();

    // Store that we've drawn this position.
    s_hit.set(idx());

    // Take a step.
    switch (s_dir) {
        case Dir::Up: s_pos_y++; break;
        case Dir::Down: s_pos_y--; break;
        case Dir::Left: s_pos_x--; break;
        case Dir::Right: s_pos_x++; break;
    }

    // Bounds check (overflow wraps)
    if (s_pos_x >= WIDTH || s_pos_y >= HEIGHT || s_hit.test(idx())) {
        // Undo step, change direction, take new step.
        switch (s_dir) {
            case Dir::Up: s_pos_y--; s_dir = Dir::Left; s_pos_x--; break;
            case Dir::Down: s_pos_y++; s_dir = Dir::Right; s_pos_x++; break;
            case Dir::Left: s_pos_x++; s_dir = Dir::Down; s_pos_y--; break;
            case Dir::Right: s_pos_x--; s_dir = Dir::Up; s_pos_y++; break;
        }
    }

    // If we've hit the next position then we've filled the whole thing.
    if (s_hit.test(idx())) {
        s_fade = Fade::Out;

        // Turn off debug light.
        hw::board::set_led(false);
    }
}

void tick_out() {
    constexpr uint32_t fade_time_us = 800'000;
    constexpr uint8_t step = 255 * TICK_EVERY / fade_time_us;

    bool done = true;
    for (uint32_t & val : hw::display::raw_data()) {
        // Fade the values it.
        hw::display::Colour col;
        col.decode(val);
        col.r = col.r > step ? col.r - step : 0;
        col.g = col.g > step ? col.g - step : 0;
        col.b = col.b > step ? col.b - step : 0;
        val = col.encode();

        // Done if all are 0.
        done &= col.r == 0 && col.g == 0 && col.b == 0;
    }
    hw::display::redraw();

    if (done) {
        s_fade = Fade::Done;
    }
}

} // namespace

void enter() {
    hw::display::clear(hw::display::colours::Black);

    // Start at bottom right.
    s_pos_x = hw::display::WIDTH - 1;
    s_pos_y = 0;
    s_dir = Dir::Up;
    s_hit.reset();
    s_fade = Fade::In;

    // Start with debug pin.
    hw::board::set_led(true);
}

void leave() {
}

Scene update(uint32_t dt) {
    s_ticker_us += dt;

    if (s_ticker_us >= TICK_EVERY) {
        s_ticker_us -= TICK_EVERY;

        switch (s_fade) {
            case Fade::In: tick_in(); break;
            case Fade::Out: tick_out(); break;
            case Fade::Done: return Scene::Menu;
        }
    }

    return Scene::Splash;
}

} // namespace game::splash

