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

constexpr uint32_t FRAME_BUFFER_SIZE = TIME_PER_REQUEST * FPS * NUM_LEDS * BYTES_PER_LED;
constexpr uint32_t ADPCM_BUFFER_SIZE = TIME_PER_REQUEST * hw::sound::HQ_SAMPLING_RATE_HZ * BITS_PER_SAMPLE / 8;

// Double buffered so we can download one while playing the other.
uint8_t s_buffers[2][FRAME_BUFFER_SIZE + ADPCM_BUFFER_SIZE];
uint8_t s_reading_buffer;

hw::wifi::client::RequestState s_request;
uint32_t s_request_offset;

void make_request() {
    if (!s_request.finished) return;

    // Reset state.
    s_request_offset = 0;
    s_request.host = SERVER_HOST;
    s_request.path = "/next";
    s_request.port = SERVER_PORT;
    s_request.ud = static_cast<uint8_t*>(s_buffers[s_reading_buffer ^ 1]); // write to the other buffer
    s_request.on_data = [](void *ud, uint16_t length, const void * data) {
        uint8_t * buffer = static_cast<uint8_t*>(ud);
        const uint32_t to_copy = std::min<uint32_t>(length, FRAME_BUFFER_SIZE + ADPCM_BUFFER_SIZE - s_request_offset);
        memcpy(buffer + s_request_offset, data, to_copy);
        s_request_offset += to_copy;
    };

    // Fire off the request.
    url_request(&s_request);
}

//

uint32_t s_frame;

void advance() {
    // TODO: proper handling here

    ++s_frame;

    if (s_frame >= FPS) {
        s_frame = 0;
        s_reading_buffer ^= 1;
        make_request();
    }
}

void draw() {
    using namespace hw::display;

    const uint8_t * const frame_data = s_buffers[s_reading_buffer] + s_frame * NUM_LEDS * BYTES_PER_LED;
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
    s_reading_buffer = 0;
    s_request.finished = true; // TODO: better tracking
    make_request();

    // Draw and start playing.
    draw();
    hw::sound::hq_set_adpcm(hw::sound::Voice::v0, s_buffers[0] + FRAME_BUFFER_SIZE, TIME_PER_REQUEST * hw::sound::HQ_SAMPLING_RATE_HZ);
    hw::sound::hq_set_adpcm(hw::sound::Voice::v1, s_buffers[1] + FRAME_BUFFER_SIZE, TIME_PER_REQUEST * hw::sound::HQ_SAMPLING_RATE_HZ);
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
        advance();
        draw();
    }

    return Scene::StreamViewer;
#else
    return Scene::Menu;
#endif
}

} // namespace game::stream_viewer

