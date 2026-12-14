#pragma once

#include <algorithm>
#include <cstdint>

using namespace std;

namespace pixelforge {

/// @brief Clamps an integer channel value to [0, 255].
inline uint8_t clampByte(int value) {
    return static_cast<uint8_t>(clamp(value, 0, 255));
}

/// @brief Clamps a floating-point channel value to [0, 255].
inline uint8_t clampByte(float value) {
    return static_cast<uint8_t>(clamp(static_cast<int>(value + 0.5f), 0, 255));
}

/// @brief Tightly packed 32-bit RGBA pixel.
struct Pixel {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    uint8_t a = 255;

    bool operator==(const Pixel& other) const {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }

    bool operator!=(const Pixel& other) const {
        return !(*this == other);
    }
};

}  // namespace pixelforge
