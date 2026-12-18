#include "font.h"
#include "scenes.h"

#include "hw/input.h"
#include "hw/display.h"
#include "hw/sound.h"
#include "hw/wifi.h"

#include "utils/ticker.h"

#include <cstring>

namespace game::stream_viewer {

#if ENABLE_STREAM_VIEWER

namespace {

// TODO: move somewhere else
#define WIFI_SSID ""
#define WIFI_PW ""
#define WIFI_AUTH hw::wifi::AuthType::OPEN
#define SERVER_HOST ""
#define SERVER_PORT 80

// Must match streamer config.
constexpr uint32_t TIME_PER_REQUEST = 1;
constexpr uint32_t FPS = 15;
constexpr uint32_t NUM_LEDS = hw::display::WIDTH * hw::display::HEIGHT;
constexpr uint32_t BYTES_PER_LED = 1;
constexpr uint32_t BITS_PER_SAMPLE = 2; // ADPCM compressed

//

// Double buffered so we can download one while playing the other.
uint8_t s_frame_data[2][TIME_PER_REQUEST * FPS * NUM_LEDS * BYTES_PER_LED];
uint8_t s_adpcm_data[2][TIME_PER_REQUEST * hw::sound::HQ_SAMPLING_RATE_HZ * BITS_PER_SAMPLE / 8];

hw::wifi::client::RequestState s_request;
uint32_t s_request_offset;

void make_request() {
    if (!s_request.finished) return;

    // Reset state.
    s_request_offset = 0;
    s_request.host = SERVER_HOST;
    s_request.path = "/next";
    s_request.port = SERVER_PORT;
    s_request.ud = nullptr;
    s_request.on_data = [](void *ud, uint16_t length, const void * data) {
        const uint32_t to_copy = std::min<uint32_t>(length, sizeof(s_frame_data[0]) - s_request_offset);
        memcpy(&s_frame_data[0][0] + s_request_offset, data, to_copy);
        s_request_offset += to_copy;
    };

    // Fire off the request.
    url_request(&s_request);
}

//

uint32_t s_frame;

bool advance() {
    ++s_frame;
    return s_frame < FPS;
}

void draw() {
    using namespace hw::display;

    const uint8_t * const frame_data = s_frame_data[0] + s_frame * NUM_LEDS * BYTES_PER_LED;
    const auto raw = hw::display::raw_data();
    for (uint8_t idx = 0; idx < NUM_LEDS; idx++) {
        // R3G3B2 format.
        const uint8_t r = (frame_data[idx] & 0b00000111) >> 0;
        const uint8_t g = (frame_data[idx] & 0b00111000) >> 3;
        const uint8_t b = (frame_data[idx] & 0b11000000) >> 6;
        Colour col = colours::Black;
        col.r = r * 255 / 8;
        col.g = g * 255 / 8;
        col.b = b * 255 / 4;
        raw[idx] = col.encode();
    }
}

utils::Ticker<1'000'000 / FPS> s_new_frame;

} // namespace

#endif

void enter() {
#if ENABLE_STREAM_VIEWER
    hw::sound::hq_enter();
    s_new_frame.reset();
    s_frame = 0;
    s_request.finished = true; // TODO: better tracking

    // Draw and start playing.
    draw();
    hw::sound::hq_set_adpcm(hw::sound::Voice::v0, s_adpcm_data[0], TIME_PER_REQUEST * hw::sound::HQ_SAMPLING_RATE_HZ);
    hw::sound::hq_set_adpcm(hw::sound::Voice::v1, s_adpcm_data[1], TIME_PER_REQUEST * hw::sound::HQ_SAMPLING_RATE_HZ);
    //hw::sound::hq_set_playing(hw::sound::Voice::v0, hw::sound::VoiceState::Playing);
#endif
}

void leave() {
#if ENABLE_STREAM_VIEWER
    hw::sound::hq_leave();
    hw::wifi::client::disconnect();
#endif
}

Scene update(uint32_t dt) {
#if ENABLE_STREAM_VIEWER
    // Handle input.
    if (is_down(hw::input::B)) {
        return Scene::Menu;
    }

    switch (hw::wifi::get_status()) {
        case hw::wifi::WifiStatus::Idle:
            // Start connecting to the wifi.
            if (!hw::wifi::client::connect(WIFI_SSID, WIFI_PW, WIFI_AUTH)) {
                return Scene::Menu;
            }
            [[fallthrough]];
        case hw::wifi::WifiStatus::ClientConnecting:
            // Still waiting.
            return Scene::StreamViewer;

        case hw::wifi::WifiStatus::ClientBadAuth:
        case hw::wifi::WifiStatus::ServerHosting:
            // Bad state.
            return Scene::Menu;

        case hw::wifi::WifiStatus::ClientConnected:
            // Connected.
            break;
    }

    // Draw at a consistent rate.
    if (s_new_frame.tick(dt)) {
        if (!s_request.finished) {
            // wait
        } else if (!advance()) {
            s_frame = 0;
            make_request();
            // TODO: next
            //return Scene::Menu;
        }
        draw();
    }

    return Scene::StreamViewer;
#else
    return Scene::Menu;
#endif
}

} // namespace game::stream_viewer

