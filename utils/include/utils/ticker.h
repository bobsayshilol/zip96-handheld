#pragma once

#include <cstdint>

namespace utils {

template <uint32_t Max>
class Ticker {
    uint32_t ticker;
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

class TickerManual {
    uint32_t max;
    uint32_t ticker;
public:
    void set_max(uint32_t m) {
        max = m;
    }

    void reset() {
        ticker = 0;
    }

    bool tick(uint32_t dt) {
        ticker += dt;
        if (ticker > max) {
            ticker -= max;
            return true;
        }
        return false;
    }
};


} // namespace
