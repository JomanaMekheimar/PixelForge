#pragma once

#include "../patterns/observer/IDocumentObserver.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct ID3D11ShaderResourceView;

namespace pixelforge {

/// @brief Observer Pattern (#1): Synchronizes original and processed ImageBuffers to DirectX 11 textures.
class CanvasTextureObserver final : public IDocumentObserver {
public:
    CanvasTextureObserver(ID3D11Device* device, ID3D11DeviceContext* context);
    ~CanvasTextureObserver() override;

    CanvasTextureObserver(const CanvasTextureObserver&) = delete;
    CanvasTextureObserver& operator=(const CanvasTextureObserver&) = delete;

    void onDocumentChanged(const DocumentEvent& event) override;

    ID3D11ShaderResourceView* originalSRV() const { return originalSRV_; }
    ID3D11ShaderResourceView* processedSRV() const { return processedSRV_; }
    int imageWidth() const { return width_; }
    int imageHeight() const { return height_; }
    size_t uploadCount() const { return uploadCount_; }

private:
    struct TextureSlot {
        ID3D11Texture2D* texture = nullptr;
        ID3D11ShaderResourceView* srv = nullptr;
        int width = 0;
        int height = 0;
    };

    void releaseSlot(TextureSlot& slot);
    void uploadToSlot(TextureSlot& slot, const ImageBuffer& img);

    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    TextureSlot originalSlot_;
    TextureSlot processedSlot_;
    ID3D11ShaderResourceView* originalSRV_ = nullptr;
    ID3D11ShaderResourceView* processedSRV_ = nullptr;
    int width_ = 0;
    int height_ = 0;
    size_t uploadCount_ = 0;
};

}  // namespace pixelforge
