#pragma once

#include <cstdint>
#include <span>

namespace hw::display {

constexpr uint8_t WIDTH = 12;
constexpr uint8_t HEIGHT = 8;

struct Coord { int16_t x, y; };
struct Size { uint8_t x, y; };
struct Colour {
    uint8_t r, g, b;

    // Reduce max brightness because it's very bright.
    static inline constexpr uint8_t scale = 16;

    constexpr uint32_t encode() const {

        // Encode the RGB value as the LED strip expects to see it.
        const uint32_t grb =
            (uint32_t(g / scale) << 24) |
            (uint32_t(r / scale) << 16) |
            (uint32_t(b / scale) << 8)
        ;
        return grb;
    }

    constexpr void decode(uint32_t grb) {
        g = uint8_t(grb >> 24) * scale;
        r = uint8_t(grb >> 16) * scale;
        b = uint8_t(grb >> 8) * scale;
    }
};

namespace colours {
constexpr Colour Black{0, 0, 0};
constexpr Colour White{255, 255, 255};
constexpr Colour Grey{128, 128, 128};
constexpr Colour Red{255, 0, 0};
constexpr Colour Green{0, 255,0};
constexpr Colour Blue{0, 0, 255};
} // namespace colours

void init();
void update(uint32_t dt);

void set_pixel(Coord pos, Colour col);
void draw_image(Coord pos, Size size, const Colour * data);
void clear(Colour col);

std::span<uint32_t, WIDTH> line_data(uint8_t y);
std::span<uint32_t, WIDTH * HEIGHT> raw_data(); // Note: y is flipped.

// Helper to create images.
#define DEFINE_IMAGE(name, WIDTH, HEIGHT, ...) \
    namespace image_internal_##name { \
        using namespace hw::display; \
        using namespace hw::display::colours; \
        struct Data { \
            static inline constexpr Colour data[] = { __VA_ARGS__ }; \
        }; \
        static_assert(std::size(Data::data) == WIDTH * HEIGHT, "Incorrect data for image size"); \
    } \
    struct name { \
        static inline constexpr uint8_t width = WIDTH; \
        static inline constexpr uint8_t height = HEIGHT; \
        using ns = image_internal_##name::Data; \
    }

template <typename Image>
void draw_image(Coord pos) {
    draw_image(pos, {Image::width, Image::height}, Image::ns::data);
}

} // namespace hw::display

