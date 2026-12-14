#pragma once

#include "Pixel.h"

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace std;

namespace pixelforge {

/// @brief In-memory RGBA8 raster buffer used across filters, strategies, and UI observers.
class ImageBuffer {
public:
    ImageBuffer() = default;
    ImageBuffer(int width, int height, Pixel fill = Pixel{});

    int width() const { return width_; }
    int height() const { return height_; }
    bool empty() const { return width_ <= 0 || height_ <= 0 || pixels_.empty(); }
    size_t pixelCount() const { return pixels_.size(); }

    Pixel& at(int x, int y);
    const Pixel& at(int x, int y) const;
    Pixel sampleClamped(int x, int y) const;

    uint8_t* rawData();
    const uint8_t* rawData() const;

    vector<Pixel>& pixels() { return pixels_; }
    const vector<Pixel>& pixels() const { return pixels_; }

    ImageBuffer clone() const;
    bool equals(const ImageBuffer& other) const;

private:
    int width_ = 0;
    int height_ = 0;
    vector<Pixel> pixels_;
};

}  // namespace pixelforge
