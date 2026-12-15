#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace utils::adpcm {

//
// ADPCM-like encoding scheme.
//
// Based off of https://wiki.multimedia.cx/index.php/IMA_ADPCM
//
// Unlike ^ this is 2 bits per sample instead of 4, but still sounds OK given the hardware.
//
#define USE_2_BIT_ADPCM 1

inline constexpr int8_t ima_index_table[] = {
#if USE_2_BIT_ADPCM
    -1, 2, -3, 4,
#else
    -1, -1, -1, -1, 2, 4, 6, 8,
    -1, -1, -1, -1, 2, 4, 6, 8,
#endif
};
inline constexpr uint16_t ima_step_table[] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17,
    19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
    50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
    2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
    5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};

class Decoder {
    const uint8_t * m_data;
    uint32_t m_num_samples = 0;
    uint32_t m_pos = 0;

    int16_t m_step_index;
    int16_t m_predictor;

    uint8_t next_encoded() {
#if USE_2_BIT_ADPCM
        const uint8_t shift = (m_pos & 3) * 2;
        uint8_t encoded = m_data[m_pos / 4] >> shift;
        encoded &= 3;
#else
        const uint8_t shift = (m_pos & 1) * 4;
        uint8_t encoded = m_data[m_pos / 2] >> shift;
        encoded &= 15;
#endif
        m_pos++;
        return encoded;
    }

public:
    void reset(const uint8_t * data, uint32_t sample_count) {
        m_data = data;
        m_num_samples = sample_count;
        restart();
    }

    void restart() {
        m_pos = 0;
        m_step_index = 0;
        m_predictor = 0;
    }

    int16_t next() {
        const uint8_t encoded = next_encoded();
        const int16_t diff = calc_diff(encoded, m_step_index);
        return m_predictor += diff;
    }

    bool finished() const {
        return m_pos == m_num_samples;
    }

    // For encoder.
    static int16_t calc_diff(uint8_t encoded, int16_t & step_index) {
        const uint16_t step = ima_step_table[step_index];

#if USE_2_BIT_ADPCM
        int16_t diff = step >> 1;
        if (encoded & 1) diff += step >> 0;
        if (encoded & 2) diff = -diff;
#else
        int16_t diff = step >> 3;
        if (encoded & 1) diff += step >> 2;
        if (encoded & 2) diff += step >> 1;
        if (encoded & 4) diff += step >> 0;
        if (encoded & 8) diff = -diff;
#endif

        step_index += ima_index_table[encoded];
        step_index = std::clamp<int16_t>(step_index, 0, std::size(ima_step_table) - 1);

        return diff;
    }
};

} // namespace utils::adpcm

