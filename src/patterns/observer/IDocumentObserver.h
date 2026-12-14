#pragma once

#include "../../core/ImageBuffer.h"

#include <string>

using namespace std;

namespace pixelforge {

enum class DocumentEventType {
    ImageLoaded,
    FilterAdded,
    FilterRemoved,
    FilterUpdated,
    FilterReordered,
    PresetApplied,
    StrategyChanged,
    ExportCompleted,
    PipelineReset
};

inline const char* documentEventTypeToString(DocumentEventType type) {
    switch (type) {
        case DocumentEventType::ImageLoaded:     return "IMAGE";
        case DocumentEventType::FilterAdded:     return "ADD";
        case DocumentEventType::FilterRemoved:   return "REMOVE";
        case DocumentEventType::FilterUpdated:   return "PARAM";
        case DocumentEventType::FilterReordered: return "REORDER";
        case DocumentEventType::PresetApplied:   return "PRESET";
        case DocumentEventType::StrategyChanged: return "STRATEGY";
        case DocumentEventType::ExportCompleted: return "EXPORT";
        case DocumentEventType::PipelineReset:   return "RESET";
    }
    return "EVENT";
}

struct DocumentEvent {
    DocumentEventType type;
    string summary;
    string pipelineDescription;
    string enhancementName;
    double renderTimeMs = 0.0;
    const ImageBuffer* originalImage = nullptr;
    const ImageBuffer* processedImage = nullptr;
};

/// @brief Observer Pattern: Interface implemented by decoupled UI/analytics views listening to ImageDocument.
class IDocumentObserver {
public:
    virtual ~IDocumentObserver() = default;
    virtual void onDocumentChanged(const DocumentEvent& event) = 0;
};

}  // namespace pixelforge
