#pragma once

#include "scenes.h"

#include <cstdint>

namespace game::menu {

void enter();
Scene update(uint32_t dt);
void leave();

} // namespace game::menu
