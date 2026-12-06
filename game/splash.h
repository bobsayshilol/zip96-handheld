#pragma once

#include "scenes.h"

#include <cstdint>

namespace game::splash {

void enter();
Scene update(uint32_t dt);
void leave();

} // namespace game::splash
