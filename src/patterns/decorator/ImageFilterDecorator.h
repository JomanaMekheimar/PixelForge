#pragma once

#include "IImageSource.h"

#include <memory>
#include <sstream>
#include <iomanip>
#include <string>
#include <utility>

using namespace std;

namespace pixelforge {

/// @brief Decorator Pattern: Abstract Decorator wrapping an IImageSource and applying an effect.
class ImageFilterDecorator : public IImageSource {
public:
    ImageFilterDecorator(shared_ptr<IImageSource> wrapped, float param, bool enabled = true)
        : wrapped_(move(wrapped)), param_(param), enabled_(enabled) {}

    ImageBuffer render() const override {
        ImageBuffer img = wrapped_ ? wrapped_->render() : ImageBuffer{};
        if (enabled_ && !img.empty()) {
            applyEffect(img);
        }
        return img;
    }

    string describe() const override {
        string prefix = wrapped_ ? wrapped_->describe() : "";
        string tag = enabled_ ? getDisplayTag() : ("[" + getName() + " OFF]");
        return prefix.empty() ? tag : (prefix + " -> " + tag);
    }

    virtual string getName() const = 0;

    virtual string getDisplayTag() const {
        ostringstream oss;
        oss << getName() << "(" << fixed << setprecision(0) << param_ << ")";
        return oss.str();
    }

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }

    float getParam() const { return param_; }
    void setParam(float param) { param_ = param; }

    const shared_ptr<IImageSource>& getWrapped() const { return wrapped_; }

protected:
    virtual void applyEffect(ImageBuffer& image) const = 0;

    shared_ptr<IImageSource> wrapped_;
    float param_ = 0.0f;
    bool enabled_ = true;
};

}  // namespace pixelforge
