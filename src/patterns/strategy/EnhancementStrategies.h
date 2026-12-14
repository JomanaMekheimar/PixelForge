#pragma once

#include "IEnhancementStrategy.h"

using namespace std;

namespace pixelforge {

class NoneEnhancementStrategy final : public IEnhancementStrategy {
public:
    void apply(ImageBuffer& image) const override;
    string getName() const override { return "None (Passthrough)"; }
    string getDescription() const override {
        return "Leaves the decorated filter stack unmodified.";
    }
    EnhancementType getType() const override { return EnhancementType::None; }
};

class AutoLevelsStrategy final : public IEnhancementStrategy {
public:
    void apply(ImageBuffer& image) const override;
    string getName() const override { return "Auto-Levels"; }
    string getDescription() const override {
        return "Stretches 1st-99th percentile RGB ranges for balanced dynamic contrast.";
    }
    EnhancementType getType() const override { return EnhancementType::AutoLevels; }
};

class SharpenStrategy final : public IEnhancementStrategy {
public:
    void apply(ImageBuffer& image) const override;
    string getName() const override { return "Sharpen (3x3)"; }
    string getDescription() const override {
        return "Applies a 3x3 Laplacian sharpening convolution kernel to crisp details.";
    }
    EnhancementType getType() const override { return EnhancementType::Sharpen; }
};

class SobelEdgeStrategy final : public IEnhancementStrategy {
public:
    void apply(ImageBuffer& image) const override;
    string getName() const override { return "Sobel Edge Detection"; }
    string getDescription() const override {
        return "Computes 2D Sobel gradient magnitude to reveal structural edges.";
    }
    EnhancementType getType() const override { return EnhancementType::SobelEdge; }
};

}  // namespace pixelforge
