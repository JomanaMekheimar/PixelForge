#include "StrategyFactory.h"
#include "../strategy/EnhancementStrategies.h"
#include "../strategy/ExportStrategies.h"

#include <stdexcept>

using namespace std;

namespace pixelforge {

unique_ptr<IEnhancementStrategy> StrategyFactory::createEnhancer(EnhancementType type) {
    switch (type) {
        case EnhancementType::None:
            return make_unique<NoneEnhancementStrategy>();
        case EnhancementType::AutoLevels:
            return make_unique<AutoLevelsStrategy>();
        case EnhancementType::Sharpen:
            return make_unique<SharpenStrategy>();
        case EnhancementType::SobelEdge:
            return make_unique<SobelEdgeStrategy>();
    }
    throw invalid_argument("Unknown EnhancementType in StrategyFactory.");
}

unique_ptr<IExportStrategy> StrategyFactory::createExporter(ExportFormat format) {
    switch (format) {
        case ExportFormat::PNG:
            return make_unique<PngExportStrategy>();
        case ExportFormat::BMP:
            return make_unique<BmpExportStrategy>();
        case ExportFormat::PPM:
            return make_unique<PpmExportStrategy>();
        case ExportFormat::ASCII:
            return make_unique<AsciiArtExportStrategy>();
    }
    throw invalid_argument("Unknown ExportFormat in StrategyFactory.");
}

}  // namespace pixelforge
