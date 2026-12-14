#include "ImageDocument.h"
#include "../factory/StrategyFactory.h"

#include <algorithm>
#include <chrono>
#include <utility>

using namespace std;

namespace pixelforge {

ImageDocument::ImageDocument()
    : baseSource_(make_shared<BaseImageSource>(ImageBuffer{}, "Empty")),
      pipelineHead_(baseSource_),
      enhancementStrategy_(StrategyFactory::createEnhancer(EnhancementType::None)),
      exportStrategy_(StrategyFactory::createExporter(ExportFormat::PNG)) {}

void ImageDocument::attachObserver(IDocumentObserver* observer) {
    if (!observer) {
        return;
    }
    if (find(observers_.begin(), observers_.end(), observer) == observers_.end()) {
        observers_.push_back(observer);
    }
}

void ImageDocument::detachObserver(IDocumentObserver* observer) {
    observers_.erase(remove(observers_.begin(), observers_.end(), observer), observers_.end());
}

void ImageDocument::setBaseImage(ImageBuffer image, const string& name) {
    baseSource_ = make_shared<BaseImageSource>(move(image), name);
    rebuildAndRender(DocumentEventType::ImageLoaded, "Loaded image: " + name);
}

void ImageDocument::addFilter(FilterType type) {
    const auto& meta = FilterFactory::getMetadata(type);
    addFilter(type, meta.defaultParam);
}

void ImageDocument::addFilter(FilterType type, float param) {
    const auto& meta = FilterFactory::getMetadata(type);
    layerSpecs_.push_back(FilterLayerSpec{type, param, true});
    rebuildAndRender(DocumentEventType::FilterAdded, "Added filter: " + meta.name);
}

void ImageDocument::removeFilter(size_t index) {
    if (index >= layerSpecs_.size()) {
        return;
    }
    const string name = FilterFactory::getMetadata(layerSpecs_[index].type).name;
    layerSpecs_.erase(layerSpecs_.begin() + static_cast<ptrdiff_t>(index));
    rebuildAndRender(DocumentEventType::FilterRemoved, "Removed filter: " + name);
}

void ImageDocument::moveFilterUp(size_t index) {
    if (index == 0 || index >= layerSpecs_.size()) {
        return;
    }
    swap(layerSpecs_[index - 1], layerSpecs_[index]);
    const string name = FilterFactory::getMetadata(layerSpecs_[index - 1].type).name;
    rebuildAndRender(DocumentEventType::FilterReordered, "Moved up: " + name);
}

void ImageDocument::moveFilterDown(size_t index) {
    if (index + 1 >= layerSpecs_.size()) {
        return;
    }
    swap(layerSpecs_[index], layerSpecs_[index + 1]);
    const string name = FilterFactory::getMetadata(layerSpecs_[index + 1].type).name;
    rebuildAndRender(DocumentEventType::FilterReordered, "Moved down: " + name);
}

void ImageDocument::setFilterParam(size_t index, float param) {
    if (index >= layerSpecs_.size()) {
        return;
    }
    layerSpecs_[index].param = param;
    const string name = FilterFactory::getMetadata(layerSpecs_[index].type).name;
    rebuildAndRender(DocumentEventType::FilterUpdated, "Updated " + name + " param");
}

void ImageDocument::setFilterEnabled(size_t index, bool enabled) {
    if (index >= layerSpecs_.size()) {
        return;
    }
    layerSpecs_[index].enabled = enabled;
    const string name = FilterFactory::getMetadata(layerSpecs_[index].type).name;
    rebuildAndRender(
        DocumentEventType::FilterUpdated,
        (enabled ? "Enabled " : "Disabled ") + name);
}

void ImageDocument::applyPreset(const string& presetName) {
    layerSpecs_ = FilterFactory::createPresetLayers(presetName);
    rebuildAndRender(DocumentEventType::PresetApplied, "Applied preset: " + presetName);
}

void ImageDocument::clearFilters() {
    layerSpecs_.clear();
    enhancementStrategy_ = StrategyFactory::createEnhancer(EnhancementType::None);
    rebuildAndRender(DocumentEventType::PipelineReset, "Reset filter stack & enhancement");
}

void ImageDocument::setEnhancementStrategy(unique_ptr<IEnhancementStrategy> strategy) {
    if (!strategy) {
        return;
    }
    enhancementStrategy_ = move(strategy);
    rebuildAndRender(
        DocumentEventType::StrategyChanged,
        "Enhancement strategy -> " + enhancementStrategy_->getName());
}

void ImageDocument::setExportStrategy(unique_ptr<IExportStrategy> strategy) {
    if (!strategy) {
        return;
    }
    exportStrategy_ = move(strategy);
    notifyObservers(
        DocumentEventType::StrategyChanged,
        "Export strategy -> " + exportStrategy_->getFormatName());
}

bool ImageDocument::exportCurrentImage(const string& filePath, string& outError) {
    if (!exportStrategy_) {
        outError = "No export strategy selected.";
        return false;
    }
    if (!exportStrategy_->exportImage(cachedProcessed_, filePath, outError)) {
        return false;
    }
    notifyObservers(
        DocumentEventType::ExportCompleted,
        "Exported " + exportStrategy_->getFormatName() + " to " + filePath);
    return true;
}

string ImageDocument::pipelineDescription() const {
    return pipelineHead_ ? pipelineHead_->describe() : "";
}

void ImageDocument::rebuildAndRender(DocumentEventType eventType, const string& summary) {
    const auto start = chrono::steady_clock::now();

    shared_ptr<IImageSource> current = baseSource_;
    for (const auto& spec : layerSpecs_) {
        auto decorator = FilterFactory::createFilter(spec.type, current, spec.param);
        decorator->setEnabled(spec.enabled);
        current = move(decorator);
    }
    pipelineHead_ = move(current);

    cachedProcessed_ = pipelineHead_ ? pipelineHead_->render() : ImageBuffer{};
    if (enhancementStrategy_ && !cachedProcessed_.empty()) {
        enhancementStrategy_->apply(cachedProcessed_);
    }

    const auto end = chrono::steady_clock::now();
    lastRenderTimeMs_ = chrono::duration<double, milli>(end - start).count();

    notifyObservers(eventType, summary);
}

void ImageDocument::notifyObservers(DocumentEventType eventType, const string& summary) {
    DocumentEvent evt;
    evt.type = eventType;
    evt.summary = summary;
    evt.pipelineDescription = pipelineDescription();
    evt.enhancementName = enhancementStrategy_ ? enhancementStrategy_->getName() : "None";
    evt.renderTimeMs = lastRenderTimeMs_;
    evt.originalImage = &baseSource_->baseImage();
    evt.processedImage = &cachedProcessed_;

    // Snapshot observer list so an observer detaching itself inside callback stays safe
    const vector<IDocumentObserver*> snapshot = observers_;
    for (IDocumentObserver* observer : snapshot) {
        if (observer) {
            observer->onDocumentChanged(evt);
        }
    }
}

}  // namespace pixelforge
