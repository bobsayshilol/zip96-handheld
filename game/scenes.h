#pragma once

#include <cstdint>

namespace game {

enum class Scene : uint8_t {
    Splash,
    Menu,
};

void enter(Scene scene);
Scene update(Scene scene, uint32_t dt);
void leave(Scene scene);

} // namespace game
