#include "scenes.h"
#include "menu.h"
#include "splash.h"

#include <cstdint>
#include <pico/assert.h>

namespace game {

void enter(Scene scene) {
    switch (scene) {
        case Scene::Menu: return menu::enter();
        case Scene::Splash: return splash::enter();
    }
}

Scene update(Scene scene, uint32_t dt) {
    switch (scene) {
        case Scene::Menu: return menu::update(dt);
        case Scene::Splash: return splash::update(dt);
    }
    // Shouldn't be possible to get here.
    hard_assert(false);
    return Scene::Splash;
}

void leave(Scene scene) {
    switch (scene) {
        case Scene::Menu: return menu::leave();
        case Scene::Splash: return splash::leave();
    }
}

} // namespace game
