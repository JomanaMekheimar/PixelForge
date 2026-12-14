#pragma once

#include "../../core/ImageBuffer.h"

#include <string>

using namespace std;

namespace pixelforge {

enum class EnhancementType {
    None,
    AutoLevels,
    Sharpen,
    SobelEdge
};

/// @brief Strategy Pattern: Abstract post-processing algorithm applied after the Decorator chain.
class IEnhancementStrategy {
public:
    virtual ~IEnhancementStrategy() = default;

    virtual void apply(ImageBuffer& image) const = 0;
    virtual string getName() const = 0;
    virtual string getDescription() const = 0;
    virtual EnhancementType getType() const = 0;
};

}  // namespace pixelforge
