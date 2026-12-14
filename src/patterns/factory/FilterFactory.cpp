#include "FilterFactory.h"
#include "../decorator/ConcreteFilters.h"

#include <stdexcept>
#include <utility>

using namespace std;

namespace pixelforge {

const vector<FilterMetadata>& FilterFactory::getCatalog() {
    static const vector<FilterMetadata> kCatalog = {
        {FilterType::Grayscale,   "Grayscale",    "Color",    "Desaturates pixels using perceptual Rec.601 luminance.",   "Intensity",  "%",  100.0f,   0.0f, 100.0f},
        {FilterType::Sepia,       "Sepia",        "Color",    "Applies warm vintage sepia tone transformation.",           "Intensity",  "%",   80.0f,   0.0f, 100.0f},
        {FilterType::Brightness,  "Brightness",   "Color",    "Shifts RGB intensity linearly up or down.",               "Exposure",   "",    15.0f, -100.0f, 100.0f},
        {FilterType::Contrast,    "Contrast",     "Color",    "Expands or compresses tonal contrast around midpoint.",    "Boost",      "",    25.0f, -100.0f, 100.0f},
        {FilterType::Invert,      "Invert",       "Color",    "Inverts color channels for negative film look.",          "Blend",      "%",  100.0f,   0.0f, 100.0f},
        {FilterType::BoxBlur,     "Box Blur",     "Spatial",  "Fast two-pass separable box blur convolution.",           "Radius",     "px",   3.0f,   1.0f,  12.0f},
        {FilterType::Vignette,    "Vignette",     "Spatial",  "Darkens frame corners radially toward edges.",            "Falloff",    "%",   55.0f,   0.0f, 100.0f},
        {FilterType::Pixelate,    "Pixelate",     "Spatial",  "Downsamples pixels into crisp mosaic blocks.",            "Block Size", "px",   8.0f,   2.0f,  24.0f},
        {FilterType::FrameBorder, "Frame Border", "Overlay",  "Draws a studio charcoal frame with warm inner matte.",    "Width",      "px",  16.0f,   4.0f,  40.0f},
        {FilterType::Watermark,   "Watermark",    "Overlay",  "Stamps a PixelForge signature in the bottom-right corner.", "Opacity",    "%",   70.0f,  10.0f, 100.0f}
    };
    return kCatalog;
}

const FilterMetadata& FilterFactory::getMetadata(FilterType type) {
    for (const auto& meta : getCatalog()) {
        if (meta.type == type) {
            return meta;
        }
    }
    throw invalid_argument("Unknown FilterType requested from FilterFactory.");
}

shared_ptr<ImageFilterDecorator> FilterFactory::createFilter(
    FilterType type,
    shared_ptr<IImageSource> source,
    float param) {
    switch (type) {
        case FilterType::Grayscale:
            return make_shared<GrayscaleDecorator>(move(source), param);
        case FilterType::Sepia:
            return make_shared<SepiaDecorator>(move(source), param);
        case FilterType::Brightness:
            return make_shared<BrightnessDecorator>(move(source), param);
        case FilterType::Contrast:
            return make_shared<ContrastDecorator>(move(source), param);
        case FilterType::Invert:
            return make_shared<InvertDecorator>(move(source), param);
        case FilterType::BoxBlur:
            return make_shared<BoxBlurDecorator>(move(source), param);
        case FilterType::Vignette:
            return make_shared<VignetteDecorator>(move(source), param);
        case FilterType::Pixelate:
            return make_shared<PixelateDecorator>(move(source), param);
        case FilterType::FrameBorder:
            return make_shared<FrameBorderDecorator>(move(source), param);
        case FilterType::Watermark:
            return make_shared<WatermarkDecorator>(move(source), param);
    }
    throw invalid_argument("Unhandled FilterType in FilterFactory::createFilter.");
}

shared_ptr<ImageFilterDecorator> FilterFactory::createDefaultFilter(
    FilterType type,
    shared_ptr<IImageSource> source) {
    const auto& meta = getMetadata(type);
    return createFilter(type, move(source), meta.defaultParam);
}

vector<string> FilterFactory::getPresetNames() {
    return {"Vintage Film", "Noir Cinema", "Retro Arcade", "Gallery Print"};
}

vector<FilterLayerSpec> FilterFactory::createPresetLayers(const string& presetName) {
    if (presetName == "Vintage Film") {
        return {
            {FilterType::Sepia, 70.0f, true},
            {FilterType::Contrast, 15.0f, true},
            {FilterType::Vignette, 55.0f, true},
            {FilterType::FrameBorder, 14.0f, true}
        };
    }
    if (presetName == "Noir Cinema") {
        return {
            {FilterType::Grayscale, 100.0f, true},
            {FilterType::Contrast, 35.0f, true},
            {FilterType::Vignette, 70.0f, true}
        };
    }
    if (presetName == "Retro Arcade") {
        return {
            {FilterType::Pixelate, 8.0f, true},
            {FilterType::Contrast, 25.0f, true},
            {FilterType::FrameBorder, 10.0f, true}
        };
    }
    if (presetName == "Gallery Print") {
        return {
            {FilterType::Brightness, 8.0f, true},
            {FilterType::Contrast, 12.0f, true},
            {FilterType::FrameBorder, 24.0f, true},
            {FilterType::Watermark, 65.0f, true}
        };
    }
    return {};
}

}  // namespace pixelforge
