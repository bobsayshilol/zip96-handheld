#pragma once

#include <cstdint>

namespace game {

// All the available scenes.
// X(enum, namespace)
#define FOR_ALL_SCENES(x) \
    x(Menu, menu) \
    x(Splash, splash) \
    x(TestMotor, test_motor) \
    x(TestTemp, test_sensors) \
    x(Battery, battery) \
    x(Sequencer, sequencer) \
    x(BadApple, apple) \
    x(StreamViewer, stream_viewer) \
    // line intentionally blank

// Enum for each scene.
enum class Scene : uint8_t {
#define X(e, n) e,
FOR_ALL_SCENES(X)
#undef X
};

void enter(Scene scene);
Scene update(Scene scene, uint32_t dt);
void leave(Scene scene);

// Define entry points.
#define X(e, n) namespace n { void enter(); Scene update(uint32_t dt); void leave(); }
FOR_ALL_SCENES(X)
#undef X

} // namespace game
