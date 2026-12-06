#include "hw/board.h"
#include "hw/input.h"
#include "hw/display.h"
#include "hw/sound.h"
#include "hw/vibrate.h"

#include "scenes.h"

#include <pico/time.h>

int main() {
    hw::board::init(); // must come first
    hw::display::init();
    hw::input::init();
    hw::sound::init();
    hw::vibrate::init();

    auto current_scene = game::Scene::Splash;
    game::enter(current_scene);

    uint32_t last = time_us_32();
    while (true) {
        // Timer update.
        const uint32_t now = time_us_32();
        const uint32_t dt = now - last;
        last = now;

        // Do updates.
        hw::board::update();
        hw::display::update();
        hw::input::update();
        hw::sound::update();
        hw::vibrate::update();

        // Do logic.
        const auto next_scene = game::update(current_scene, dt);
        if (next_scene != current_scene) {
            game::leave(current_scene);
            current_scene = next_scene;
            game::enter(current_scene);
        }

        // Redraw the screen.
        hw::display::redraw();
    }

    return 0;
}
