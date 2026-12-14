#pragma once

#include "IDocumentObserver.h"
#include "../decorator/BaseImageSource.h"
#include "../decorator/IImageSource.h"
#include "../factory/FilterFactory.h"
#include "../strategy/IEnhancementStrategy.h"
#include "../strategy/IExportStrategy.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

using namespace std;

namespace pixelforge {

/// @brief Observer Pattern: Concrete Subject owning the non-destructive image pipeline and strategies.
class ImageDocument {
public:
    ImageDocument();

    void attachObserver(IDocumentObserver* observer);
    void detachObserver(IDocumentObserver* observer);
    size_t observerCount() const { return observers_.size(); }

    void setBaseImage(ImageBuffer image, const string& name);

    void addFilter(FilterType type);
    void addFilter(FilterType type, float param);
    void removeFilter(size_t index);
    void moveFilterUp(size_t index);
    void moveFilterDown(size_t index);
    void setFilterParam(size_t index, float param);
    void setFilterEnabled(size_t index, bool enabled);
    void applyPreset(const string& presetName);
    void clearFilters();

    void setEnhancementStrategy(unique_ptr<IEnhancementStrategy> strategy);
    void setExportStrategy(unique_ptr<IExportStrategy> strategy);
    bool exportCurrentImage(const string& filePath, string& outError);

    const ImageBuffer& originalImage() const { return baseSource_->baseImage(); }
    const ImageBuffer& processedImage() const { return cachedProcessed_; }
    const vector<FilterLayerSpec>& layers() const { return layerSpecs_; }
    string pipelineDescription() const;
    double lastRenderTimeMs() const { return lastRenderTimeMs_; }

    const IEnhancementStrategy& enhancementStrategy() const { return *enhancementStrategy_; }
    const IExportStrategy& exportStrategy() const { return *exportStrategy_; }
    const string& baseImageName() const { return baseSource_->name(); }

private:
    void rebuildAndRender(DocumentEventType eventType, const string& summary);
    void notifyObservers(DocumentEventType eventType, const string& summary);

    shared_ptr<BaseImageSource> baseSource_;
    vector<FilterLayerSpec> layerSpecs_;
    shared_ptr<IImageSource> pipelineHead_;

    unique_ptr<IEnhancementStrategy> enhancementStrategy_;
    unique_ptr<IExportStrategy> exportStrategy_;

    ImageBuffer cachedProcessed_;
    double lastRenderTimeMs_ = 0.0;
    vector<IDocumentObserver*> observers_;
};

}  // namespace pixelforge
