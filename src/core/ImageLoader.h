#pragma once

#include "ImageBuffer.h"

#include <string>
#include <vector>

using namespace std;

namespace pixelforge {

/// @brief Loads raster images from disk via GDI+ and generates built-in procedural studio scenes.
class ImageLoader {
public:
    static bool loadFromFile(const string& path, ImageBuffer& outImage, string& outError);

    static vector<string> getSampleNames();
    static ImageBuffer generateSample(const string& sampleName);

    static ImageBuffer generateSunsetLandscape(int width = 800, int height = 500);
    static ImageBuffer generateStudioColorChart(int width = 800, int height = 500);
    static ImageBuffer generateNeonCityGrid(int width = 800, int height = 500);
};

}  // namespace pixelforge
