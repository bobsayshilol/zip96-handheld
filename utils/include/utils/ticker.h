#pragma once

#include <cstdint>

namespace utils {

template <uint32_t Max>
class Ticker {
    uint32_t ticker = 0;
public:
    void reset() {
        ticker = 0;
    }

    bool tick(uint32_t dt) {
        ticker += dt;
        if (ticker > Max) {
            ticker -= Max;
            return true;
        }
        return false;
    }
};

} // namespace
