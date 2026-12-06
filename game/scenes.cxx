#include "scenes.h"

#include <cstdint>
#include <pico/assert.h>

namespace game {

void enter(Scene scene) {
    switch (scene) {
#define X(e, n) case Scene::e : return n::enter();
FOR_ALL_SCENES(X)
#undef X
    }
}

Scene update(Scene scene, uint32_t dt) {
    switch (scene) {
#define X(e, n) case Scene::e : return n::update(dt);
FOR_ALL_SCENES(X)
#undef X
    }

    // Shouldn't be possible to get here.
    hard_assert(false);
    return Scene::Splash;
}

void leave(Scene scene) {
    switch (scene) {
#define X(e, n) case Scene::e : return n::leave();
FOR_ALL_SCENES(X)
#undef X
    }
}

} // namespace game
