#include "ImageBuffer.h"

#include <algorithm>
#include <stdexcept>

using namespace std;

namespace pixelforge {

ImageBuffer::ImageBuffer(int width, int height, Pixel fill)
    : width_(width > 0 ? width : 0),
      height_(height > 0 ? height : 0),
      pixels_(static_cast<size_t>(width_) * static_cast<size_t>(height_), fill) {}

Pixel& ImageBuffer::at(int x, int y) {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        throw out_of_range("ImageBuffer::at coordinates out of range");
    }
    return pixels_[static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)];
}

const Pixel& ImageBuffer::at(int x, int y) const {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        throw out_of_range("ImageBuffer::at coordinates out of range");
    }
    return pixels_[static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)];
}

Pixel ImageBuffer::sampleClamped(int x, int y) const {
    if (empty()) {
        return Pixel{};
    }
    const int cx = clamp(x, 0, width_ - 1);
    const int cy = clamp(y, 0, height_ - 1);
    return pixels_[static_cast<size_t>(cy) * static_cast<size_t>(width_) + static_cast<size_t>(cx)];
}

uint8_t* ImageBuffer::rawData() {
    return pixels_.empty() ? nullptr : &pixels_[0].r;
}

const uint8_t* ImageBuffer::rawData() const {
    return pixels_.empty() ? nullptr : &pixels_[0].r;
}

ImageBuffer ImageBuffer::clone() const {
    return *this;
}

bool ImageBuffer::equals(const ImageBuffer& other) const {
    return width_ == other.width_ && height_ == other.height_ && pixels_ == other.pixels_;
}

}  // namespace pixelforge
