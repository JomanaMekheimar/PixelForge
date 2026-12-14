#pragma once

#include "../patterns/observer/IDocumentObserver.h"

#include <array>
#include <cstddef>

using namespace std;

namespace pixelforge {

/// @brief Observer Pattern (#2): Computes live normalized RGB & Luminance histograms on document updates.
class HistogramObserver final : public IDocumentObserver {
public:
    void onDocumentChanged(const DocumentEvent& event) override;

    const array<float, 256>& redBins() const { return red_; }
    const array<float, 256>& greenBins() const { return green_; }
    const array<float, 256>& blueBins() const { return blue_; }
    const array<float, 256>& lumaBins() const { return luma_; }

    float meanRed() const { return meanR_; }
    float meanGreen() const { return meanG_; }
    float meanBlue() const { return meanB_; }
    float meanLuma() const { return meanLuma_; }
    float shadowPct() const { return shadowPct_; }
    float midtonePct() const { return midtonePct_; }
    float highlightPct() const { return highlightPct_; }
    size_t updateCount() const { return updateCount_; }

private:
    array<float, 256> red_{};
    array<float, 256> green_{};
    array<float, 256> blue_{};
    array<float, 256> luma_{};

    float meanR_ = 0.0f;
    float meanG_ = 0.0f;
    float meanB_ = 0.0f;
    float meanLuma_ = 0.0f;
    float shadowPct_ = 0.0f;
    float midtonePct_ = 0.0f;
    float highlightPct_ = 0.0f;
    size_t updateCount_ = 0;
};

}  // namespace pixelforge
