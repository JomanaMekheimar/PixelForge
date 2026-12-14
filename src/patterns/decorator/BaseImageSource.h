#pragma once

#include "IImageSource.h"

#include <string>
#include <utility>

using namespace std;

namespace pixelforge {

/// @brief Decorator Pattern: Concrete Component wrapping the unmodified base image.
class BaseImageSource final : public IImageSource {
public:
    BaseImageSource(ImageBuffer image, string name)
        : baseImage_(move(image)), name_(move(name)) {}

    ImageBuffer render() const override {
        return baseImage_.clone();
    }

    string describe() const override {
        return name_.empty() ? "BaseImage" : name_;
    }

    const ImageBuffer& baseImage() const { return baseImage_; }
    const string& name() const { return name_; }

private:
    ImageBuffer baseImage_;
    string name_;
};

}  // namespace pixelforge
