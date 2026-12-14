#pragma once

#include "ImageFilterDecorator.h"

using namespace std;

namespace pixelforge {

class GrayscaleDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "Grayscale"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class SepiaDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "Sepia"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class BrightnessDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "Brightness"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class ContrastDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "Contrast"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class InvertDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "Invert"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class BoxBlurDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "BoxBlur"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class VignetteDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "Vignette"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class PixelateDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "Pixelate"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class FrameBorderDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "FrameBorder"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

class WatermarkDecorator final : public ImageFilterDecorator {
public:
    using ImageFilterDecorator::ImageFilterDecorator;
    string getName() const override { return "Watermark"; }
protected:
    void applyEffect(ImageBuffer& image) const override;
};

}  // namespace pixelforge
