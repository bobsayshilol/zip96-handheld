#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace utils::adpcm {

// Based off of https://wiki.multimedia.cx/index.php/IMA_ADPCM
inline constexpr int8_t ima_index_table[] = {
    -1, -1, -1, -1, 2, 4, 6, 8,
    -1, -1, -1, -1, 2, 4, 6, 8,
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

    uint8_t next_nibble() {
        const uint8_t shift = (m_pos & 1) ? 4 : 0;
        uint8_t nibble = m_data[m_pos / 2] >> shift;
        nibble &= 0xF;
        m_pos++;
        return nibble;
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
        const uint8_t nibble = next_nibble();
        const int16_t diff = calc_diff(nibble, m_step_index);
        return m_predictor += diff;
    }

    bool finished() const {
        return m_pos == m_num_samples;
    }

    // For encoder.
    static int16_t calc_diff(uint8_t nibble, int16_t & step_index) {
        const uint16_t step = ima_step_table[step_index];

        const bool sign = nibble & 8;
        const uint8_t value = nibble & 7;
        int16_t diff = step >> 3;
        if (value & 4) diff += step >> 0;
        if (value & 2) diff += step >> 1;
        if (value & 1) diff += step >> 2;
        if (sign) diff = -diff;

        step_index += ima_index_table[nibble];
        step_index = std::clamp<int16_t>(step_index, 0, std::size(ima_step_table) - 1);

        return diff;
    }
};

} // namespace utils::adpcm

