#include "hw/board.h"
#include "hw/input.h"
#include "hw/display.h"
#include "hw/sound.h"
#include "hw/vibrate.h"

#include "game.h"

#include <pico/time.h>

int main() {
    hw::board::init(); // must come first
    hw::display::init();
    hw::input::init();
    hw::sound::init();
    hw::vibrate::init();
    game::init();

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
        game::update(dt);
    }

    return 0;
}
