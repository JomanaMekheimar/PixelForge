#pragma once

#include "../strategy/IEnhancementStrategy.h"
#include "../strategy/IExportStrategy.h"

#include <memory>

using namespace std;

namespace pixelforge {

/// @brief Factory Pattern: Instantiates concrete Strategy implementations for enhancement and export.
class StrategyFactory {
public:
    static unique_ptr<IEnhancementStrategy> createEnhancer(EnhancementType type);
    static unique_ptr<IExportStrategy> createExporter(ExportFormat format);
};

}  // namespace pixelforge
