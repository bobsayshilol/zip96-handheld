#include "font.h"
#include "scenes.h"

#include "hw/input.h"
#include "hw/display.h"
#include "hw/sound.h"

#include "utils/ticker.h"

#if ENABLE_SEQUENCER
#include "sound_kick.h"
#include "sound_snare.h"
#include "sound_hihat.h"
#include "sound_mmmm.h"
#endif

#include <array>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <pico/assert.h>

#define USE_TONES 0

namespace game::sequencer {

#if ENABLE_SEQUENCER

namespace {

constexpr uint32_t BPM_MAX = 200;
constexpr uint32_t BPM_MIN = 90;
constexpr uint16_t MAX_QBS = 4 * 4; // 1 bar for now

constexpr uint32_t bpm_to_qb_us(uint32_t bpm) {
    const uint32_t qb_bpm = 4 * bpm;
    const uint32_t us_per_qb = 60 * 1'000'000 / qb_bpm;
    return us_per_qb;
}

#if USE_TONES

// Minimum size for tones to play for the entire duration of a quarter note.
//constexpr uint32_t MIN_TONE_SAMPLES = bpm_to_qb_us(BPM_MIN) * uint64_t{hw::sound::HQ_SAMPLING_RATE_HZ} / 1'000'000 + 1;
// We only need 1 cycle.
constexpr uint32_t MIN_TONE_SAMPLES = uint64_t{hw::sound::HQ_SAMPLING_RATE_HZ} / static_cast<uint32_t>(hw::sound::Note::A4) + 1;

struct ToneBuffer {
    std::array<int16_t, MIN_TONE_SAMPLES> data;
    uint32_t count;
};
constexpr auto make_tone(hw::sound::Note note) {
    const uint32_t hz = static_cast<uint32_t>(note);
    const uint32_t count = hw::sound::HQ_SAMPLING_RATE_HZ / hz + 1;
    ToneBuffer data{};
    for (uint32_t s = 0; s < count; s++) {
        data.data[s] = 0x4000 * std::sin(2 * 3.14159f * hz * s / hw::sound::HQ_SAMPLING_RATE_HZ);
    }
    data.count = count;
    return data;
}
constexpr ToneBuffer tone_buffers[] = {
    make_tone(hw::sound::Note::A4),
    make_tone(hw::sound::Note::As4),
    make_tone(hw::sound::Note::B4),
    make_tone(hw::sound::Note::C5),
    make_tone(hw::sound::Note::Cs5),
    make_tone(hw::sound::Note::D5),
    make_tone(hw::sound::Note::Ds5),
    make_tone(hw::sound::Note::E5),
    make_tone(hw::sound::Note::F5),
    make_tone(hw::sound::Note::Fs5),
    make_tone(hw::sound::Note::G5),
    make_tone(hw::sound::Note::Gs5),
    make_tone(hw::sound::Note::A5),
    make_tone(hw::sound::Note::As5),
    make_tone(hw::sound::Note::B5),
    make_tone(hw::sound::Note::C6),
};

#endif

//

uint32_t s_bpm;
utils::TickerManual s_qb_ticker; // quarter beat

void adjust_bpm(int delta) {
    s_bpm += delta;
    s_bpm = std::clamp(s_bpm, BPM_MIN, BPM_MAX);
    const uint32_t us_per_qb = bpm_to_qb_us(s_bpm);
    s_qb_ticker.set_max(us_per_qb);
}

enum class Instrument : uint8_t { // 4 bits
    None = 0,
    Kick = 1 << 0,
    Snare = 1 << 1,
    HiHat = 1 << 2,
    Note = 1 << 3,
    Mask = (1 << 4) - 1,
};
enum class Note : uint8_t { // 4 bits
    Max = (1 << 4) - 1,
    Count = Max + 1,
    Mask = ((1 << 8) - 1) & ~Max,
};

class GridState {
    uint16_t m_current_qb;
    uint8_t m_grid[MAX_QBS];

public:
    void reset() {
        m_current_qb = 0;
        std::fill(std::begin(m_grid), std::end(m_grid), static_cast<uint8_t>(Instrument::None));
    }

    uint16_t current_qb() const { return m_current_qb; }

    bool is_active(uint16_t qb, Instrument ins) const {
        hard_assert(qb < MAX_QBS);
        return m_grid[qb] & static_cast<uint8_t>(ins);
    }

    void tick() {
        using hw::sound::Voice;
        using hw::sound::VoiceState;

        // Advance to next tick.
        if (++m_current_qb >= MAX_QBS) m_current_qb = 0;

        // Update the sounds.
        const uint8_t active = m_grid[m_current_qb];
        if (active & static_cast<uint8_t>(Instrument::Kick)) {
            hq_set_playing(Voice::v0, VoiceState::Paused);
            hq_set_adpcm(Voice::v0, sound_kick::data, sound_kick::num_samples);
            hq_set_playing(Voice::v0, VoiceState::Playing);
        }
        if (active & static_cast<uint8_t>(Instrument::Snare)) {
            hq_set_playing(Voice::v1, VoiceState::Paused);
            hq_set_adpcm(Voice::v1, sound_snare::data, sound_snare::num_samples);
            hq_set_playing(Voice::v1, VoiceState::Playing);
        }
        if (active & static_cast<uint8_t>(Instrument::HiHat)) {
            hq_set_playing(Voice::v2, VoiceState::Paused);
            hq_set_adpcm(Voice::v2, sound_hihat::data, sound_hihat::num_samples);
            hq_set_playing(Voice::v2, VoiceState::Playing);
        }
#if USE_TONES
        if (active & static_cast<uint8_t>(Instrument::Note)) {
            hq_set_playing(Voice::v3, VoiceState::Paused);
            const uint8_t idx = (active & static_cast<uint8_t>(Note::Mask)) >> 4;
            static_assert(std::size(tone_buffers) == static_cast<uint8_t>(Note::Count));
            const auto & buffer = tone_buffers[idx];
            hq_set_raw(Voice::v3, buffer.data.data(), buffer.count);
            hq_set_playing(Voice::v3, VoiceState::Repeat);
        } else {
            hq_set_playing(Voice::v3, VoiceState::Paused);
        }
#else
        if (active & static_cast<uint8_t>(Instrument::Note)) {
            hq_set_playing(Voice::v3, VoiceState::Paused);
            hq_set_adpcm(Voice::v3, sound_mmmm::data, sound_mmmm::num_samples);
            hq_set_playing(Voice::v3, VoiceState::Playing);
        }
#endif
    }

    void toggle(uint16_t qb, Instrument ins) {
        hard_assert(qb < MAX_QBS);
        m_grid[qb] ^= static_cast<uint8_t>(ins);
    }

    void set_note(uint16_t qb, Note note) {
        hard_assert(qb < MAX_QBS);
        m_grid[qb] = (m_grid[qb] & ~static_cast<uint8_t>(Note::Mask)) | (static_cast<uint8_t>(note) << 4);
    }
} s_grid_state;

//

enum class Screen {
    BPM,
    Sequencer,
    Note,
} s_screen;

int16_t s_scroll_x;
uint16_t s_grid_qb;
uint8_t s_grid_ins;
uint8_t s_grid_note;
utils::Ticker<100'000> s_scroll_x_ticker, s_scroll_y_ticker;

int16_t to_ui_x(uint16_t qb) { return 1 * qb - s_scroll_x; }
int16_t to_ui_y(uint16_t note) { return 1 + 2 * note; }

void draw() {
    using namespace hw::display;

    clear(colours::Black);

    switch (s_screen) {
        case Screen::BPM: {
            // Print the current BPM.
            font::draw_small({0, 0}, colours::Blue, "BPM");
            char bpm[4];
            snprintf(bpm, sizeof(bpm), "%3lu", s_bpm);
            font::draw_small({0, 4}, colours::Blue, bpm);
        } break;

        case Screen::Sequencer: {
            // Draw the grid.
            for (uint16_t qb = 0; qb < MAX_QBS; qb++) { // TODO: less lazy
                // Marker for every beat.
                if ((qb % 4) == 0) {
                    set_pixel({to_ui_x(qb), 0}, colours::White);
                }

                for (uint8_t note = 0; note < 4; note++) {
                    const Instrument ins = static_cast<Instrument>(1 << note);
                    const Colour col = s_grid_state.is_active(qb, ins) ? colours::Green : colours::Grey;
                    set_pixel({to_ui_x(qb), to_ui_y(note)}, col);
                }
            }

            // Add current beat.
            const uint16_t current_qb = s_grid_state.current_qb();
            set_pixel({to_ui_x(current_qb), 0}, colours::Red);

            // Current location.
            set_pixel({to_ui_x(s_grid_qb), to_ui_y(s_grid_ins)}, colours::Blue);
        } break;

        case Screen::Note: {
            // Print the current note.
            const char * str = "?";
            switch (s_grid_note) {
                case  0: str = "A 4"; break;
                case  1: str = "As4"; break;
                case  2: str = "B 4"; break;
                case  3: str = "C 5"; break;
                case  4: str = "Cs5"; break;
                case  5: str = "D 5"; break;
                case  6: str = "Ds5"; break;
                case  7: str = "E 5"; break;
                case  8: str = "F 5"; break;
                case  9: str = "Fs5"; break;
                case 10: str = "G 5"; break;
                case 11: str = "Gs5"; break;
                case 12: str = "A 5"; break;
                case 13: str = "As5"; break;
                case 14: str = "B 5"; break;
                case 15: str = "C 6"; break;
            }
            font::draw_small({0, 2}, colours::Blue, str);
        } break;
    }
}

bool bpm_update(uint32_t dt) {
    bool redraw = false;

    if (is_held(hw::input::Button::Left)) {
        if (is_down(hw::input::Button::Left) || s_scroll_x_ticker.tick(dt)) {
            adjust_bpm(-1);
            redraw = true;
        }
    } else if (is_held(hw::input::Button::Right)) {
        if (is_down(hw::input::Button::Right) || s_scroll_x_ticker.tick(dt)) {
            adjust_bpm(1);
            redraw = true;
        }
    } else {
        s_scroll_x_ticker.reset();
    }

    // Reset back to grid.
    if (is_down(hw::input::Button::Up)) {
        s_screen = Screen::Note;
        redraw = true;
    } else if (is_down(hw::input::Button::Down)) {
        s_screen = Screen::Sequencer;
        s_grid_qb = 0;
        s_grid_ins = 0;
        redraw = true;
    }

    return redraw;
}

bool grid_update(uint32_t dt) {
    bool redraw = false;

    // Left and right wrap.
    if (is_held(hw::input::Button::Left)) {
        if (is_down(hw::input::Button::Left) || s_scroll_x_ticker.tick(dt)) {
            if (s_grid_qb == 0) s_grid_qb = MAX_QBS;
            s_grid_qb--;
            redraw = true;
        }
    } else if (is_held(hw::input::Button::Right)) {
        if (is_down(hw::input::Button::Right) || s_scroll_x_ticker.tick(dt)) {
            s_grid_qb++;
            if (s_grid_qb >= MAX_QBS) s_grid_qb = 0;
            redraw = true;
        }
    } else {
        s_scroll_x_ticker.reset();
    }

    // Scrolling.
    // TODO: less lazy
    while (to_ui_x(s_grid_qb) < 0) --s_scroll_x;
    while (to_ui_x(s_grid_qb) >= hw::display::WIDTH) ++s_scroll_x;

    // Up and down change screen.
    if (is_held(hw::input::Button::Up)) {
        if (is_down(hw::input::Button::Up) || s_scroll_y_ticker.tick(dt)) {
            if (s_grid_ins == 0) s_screen = Screen::BPM;
            else s_grid_ins--;
            redraw = true;
        }
    } else if (is_held(hw::input::Button::Down)) {
        if (is_down(hw::input::Button::Down) || s_scroll_y_ticker.tick(dt)) {
            if (s_grid_ins == 3) s_screen = Screen::Note;
            else s_grid_ins++;
            redraw = true;
        }
    } else {
        s_scroll_y_ticker.reset();
    }

    // Toggle button.
    if (is_down(hw::input::Button::A)) {
        const Instrument ins = static_cast<Instrument>(1 << s_grid_ins);
        s_grid_state.toggle(s_grid_qb, ins);
        const Note note = static_cast<Note>(s_grid_note);
        s_grid_state.set_note(s_grid_qb, note);
        redraw = true;
    }

    return redraw;
}

bool note_update(uint32_t dt) {
    bool redraw = false;

    if (is_down(hw::input::Button::Left)) {
        if (s_grid_note == 0) s_grid_note = static_cast<uint8_t>(Note::Count);
        s_grid_note--;
        redraw = true;
    } else if (is_down(hw::input::Button::Right)) {
        s_grid_note++;
        if (s_grid_note == static_cast<uint8_t>(Note::Count)) s_grid_note = 0;
        redraw = true;
    }

    // Reset back to grid.
    if (is_down(hw::input::Button::Up)) {
        s_screen = Screen::Sequencer;
        s_grid_qb = 0;
        s_grid_ins = 3;
        redraw = true;
    } else if (is_down(hw::input::Button::Down)) {
        s_screen = Screen::BPM;
        redraw = true;
    }

    return redraw;
}

} // namespace

#endif

void enter() {
#if ENABLE_SEQUENCER
    hw::sound::hq_enter();

    // Setup.
    s_bpm = 120;
    adjust_bpm(0);
    s_qb_ticker.reset();
    s_grid_state.reset();

    // Draw first frame.
    s_screen = Screen::Sequencer;
    s_scroll_x_ticker.reset();
    s_scroll_y_ticker.reset();
    s_scroll_x = 0;
    s_grid_qb = 0;
    s_grid_ins = 0;
    s_grid_note = static_cast<uint8_t>(Note::Count) / 2;
    draw();
#endif
}

void leave() {
#if ENABLE_SEQUENCER
    hw::sound::hq_leave();
#endif
}

Scene update(uint32_t dt) {
#if ENABLE_SEQUENCER
    // Handle input.
    if (is_down(hw::input::B)) {
        return Scene::Menu;
    }

    // Handle the UI.
    bool redraw = false;
    switch (s_screen) {
        case Screen::BPM:
            redraw = bpm_update(dt);
            break;
        case Screen::Sequencer:
            redraw = grid_update(dt);
            break;
        case Screen::Note:
            redraw = note_update(dt);
            break;
    }

    // Update logic.
    if (s_qb_ticker.tick(dt)) {
        s_grid_state.tick();
        redraw = true;
    }

    if (redraw) draw();

    return Scene::Sequencer;
#else
    return Scene::Menu;
#endif
}

} // namespace game::sequencer

