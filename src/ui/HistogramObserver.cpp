#include "HistogramObserver.h"

#include <algorithm>
#include <cstdint>

using namespace std;

namespace pixelforge {

void HistogramObserver::onDocumentChanged(const DocumentEvent& event) {
    if (!event.processedImage || event.processedImage->empty()) {
        return;
    }

    const ImageBuffer& img = *event.processedImage;
    array<uint32_t, 256> countR{};
    array<uint32_t, 256> countG{};
    array<uint32_t, 256> countB{};
    array<uint32_t, 256> countL{};

    double sumR = 0.0, sumG = 0.0, sumB = 0.0, sumL = 0.0;
    uint32_t shadows = 0, midtones = 0, highlights = 0;

    for (const Pixel& p : img.pixels()) {
        ++countR[p.r];
        ++countG[p.g];
        ++countB[p.b];
        const uint8_t l = clampByte(0.299f * p.r + 0.587f * p.g + 0.114f * p.b);
        ++countL[l];

        sumR += p.r;
        sumG += p.g;
        sumB += p.b;
        sumL += l;

        if (l < 85) {
            ++shadows;
        } else if (l < 170) {
            ++midtones;
        } else {
            ++highlights;
        }
    }

    uint32_t maxPeak = 1;
    for (int i = 0; i < 256; ++i) {
        maxPeak = max({maxPeak, countR[i], countG[i], countB[i], countL[i]});
    }

    const float invPeak = 1.0f / static_cast<float>(maxPeak);
    for (int i = 0; i < 256; ++i) {
        red_[i] = min(1.0f, static_cast<float>(countR[i]) * invPeak);
        green_[i] = min(1.0f, static_cast<float>(countG[i]) * invPeak);
        blue_[i] = min(1.0f, static_cast<float>(countB[i]) * invPeak);
        luma_[i] = min(1.0f, static_cast<float>(countL[i]) * invPeak);
    }

    const double total = static_cast<double>(max<size_t>(1, img.pixelCount()));
    meanR_ = static_cast<float>(sumR / total);
    meanG_ = static_cast<float>(sumG / total);
    meanB_ = static_cast<float>(sumB / total);
    meanLuma_ = static_cast<float>(sumL / total);

    shadowPct_ = static_cast<float>((shadows * 100.0) / total);
    midtonePct_ = static_cast<float>((midtones * 100.0) / total);
    highlightPct_ = static_cast<float>((highlights * 100.0) / total);
    ++updateCount_;
}

}  // namespace pixelforge
