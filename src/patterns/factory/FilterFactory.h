#pragma once

#include "../decorator/ImageFilterDecorator.h"

#include <memory>
#include <string>
#include <vector>

using namespace std;

namespace pixelforge {

enum class FilterType {
    Grayscale,
    Sepia,
    Brightness,
    Contrast,
    Invert,
    BoxBlur,
    Vignette,
    Pixelate,
    FrameBorder,
    Watermark
};

struct FilterMetadata {
    FilterType type;
    string name;
    string category;
    string description;
    string paramLabel;
    string paramUnit;
    float defaultParam;
    float minParam;
    float maxParam;
};

struct FilterLayerSpec {
    FilterType type;
    float param = 0.0f;
    bool enabled = true;
};

/// @brief Factory Pattern: Centralizes creation, metadata catalog, and preset assembly for filter decorators.
class FilterFactory {
public:
    static shared_ptr<ImageFilterDecorator> createFilter(
        FilterType type,
        shared_ptr<IImageSource> source,
        float param);

    static shared_ptr<ImageFilterDecorator> createDefaultFilter(
        FilterType type,
        shared_ptr<IImageSource> source);

    static const vector<FilterMetadata>& getCatalog();
    static const FilterMetadata& getMetadata(FilterType type);

    static vector<string> getPresetNames();
    static vector<FilterLayerSpec> createPresetLayers(const string& presetName);
};

}  // namespace pixelforge
