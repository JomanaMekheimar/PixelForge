#include "EnhancementStrategies.h"

#include <algorithm>
#include <array>
#include <cmath>

using namespace std;

namespace pixelforge {

void NoneEnhancementStrategy::apply(ImageBuffer& /*image*/) const {}

void AutoLevelsStrategy::apply(ImageBuffer& image) const {
    if (image.empty()) {
        return;
    }

    array<int, 256> histR{};
    array<int, 256> histG{};
    array<int, 256> histB{};

    for (const Pixel& p : image.pixels()) {
        ++histR[p.r];
        ++histG[p.g];
        ++histB[p.b];
    }

    const int total = static_cast<int>(image.pixelCount());
    const int lowCut = max(1, total / 100);
    const int highCut = max(1, total / 100);

    auto findBounds = [&](const array<int, 256>& hist) -> pair<int, int> {
        int acc = 0;
        int minV = 0;
        for (int i = 0; i < 256; ++i) {
            acc += hist[i];
            if (acc >= lowCut) {
                minV = i;
                break;
            }
        }
        acc = 0;
        int maxV = 255;
        for (int i = 255; i >= 0; --i) {
            acc += hist[i];
            if (acc >= highCut) {
                maxV = i;
                break;
            }
        }
        if (maxV <= minV) {
            return {0, 255};
        }
        return {minV, maxV};
    };

    const auto [minR, maxR] = findBounds(histR);
    const auto [minG, maxG] = findBounds(histG);
    const auto [minB, maxB] = findBounds(histB);

    const float scaleR = 255.0f / static_cast<float>(maxR - minR);
    const float scaleG = 255.0f / static_cast<float>(maxG - minG);
    const float scaleB = 255.0f / static_cast<float>(maxB - minB);

    for (Pixel& p : image.pixels()) {
        p.r = clampByte(static_cast<float>(p.r - minR) * scaleR);
        p.g = clampByte(static_cast<float>(p.g - minG) * scaleG);
        p.b = clampByte(static_cast<float>(p.b - minB) * scaleB);
    }
}

void SharpenStrategy::apply(ImageBuffer& image) const {
    if (image.empty()) {
        return;
    }

    const ImageBuffer src = image.clone();
    const int w = src.width();
    const int h = src.height();

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Pixel c = src.sampleClamped(x, y);
            const Pixel n = src.sampleClamped(x, y - 1);
            const Pixel s = src.sampleClamped(x, y + 1);
            const Pixel wPx = src.sampleClamped(x - 1, y);
            const Pixel ePx = src.sampleClamped(x + 1, y);

            const int r = 5 * c.r - n.r - s.r - wPx.r - ePx.r;
            const int g = 5 * c.g - n.g - s.g - wPx.g - ePx.g;
            const int b = 5 * c.b - n.b - s.b - wPx.b - ePx.b;

            image.at(x, y) = Pixel{clampByte(r), clampByte(g), clampByte(b), c.a};
        }
    }
}

void SobelEdgeStrategy::apply(ImageBuffer& image) const {
    if (image.empty()) {
        return;
    }

    const int w = image.width();
    const int h = image.height();
    vector<float> luma(static_cast<size_t>(w) * static_cast<size_t>(h), 0.0f);

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Pixel& p = image.at(x, y);
            luma[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] =
                0.299f * p.r + 0.587f * p.g + 0.114f * p.b;
        }
    }

    auto sampleLuma = [&](int x, int y) -> float {
        const int cx = clamp(x, 0, w - 1);
        const int cy = clamp(y, 0, h - 1);
        return luma[static_cast<size_t>(cy) * static_cast<size_t>(w) + static_cast<size_t>(cx)];
    };

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const float tl = sampleLuma(x - 1, y - 1);
            const float tc = sampleLuma(x, y - 1);
            const float tr = sampleLuma(x + 1, y - 1);
            const float ml = sampleLuma(x - 1, y);
            const float mr = sampleLuma(x + 1, y);
            const float bl = sampleLuma(x - 1, y + 1);
            const float bc = sampleLuma(x, y + 1);
            const float br = sampleLuma(x + 1, y + 1);

            const float gx = -tl + tr - 2.0f * ml + 2.0f * mr - bl + br;
            const float gy = -tl - 2.0f * tc - tr + bl + 2.0f * bc + br;
            const float mag = sqrt(gx * gx + gy * gy);
            const uint8_t edge = clampByte(mag);

            // Crisp cyan-tinted luminous edge map
            image.at(x, y) = Pixel{
                clampByte(edge * 0.72f),
                clampByte(edge * 0.94f),
                edge,
                255
            };
        }
    }
}

}  // namespace pixelforge
