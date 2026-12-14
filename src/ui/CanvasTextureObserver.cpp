#include "CanvasTextureObserver.h"

#include <d3d11.h>

namespace pixelforge {

CanvasTextureObserver::CanvasTextureObserver(ID3D11Device* device, ID3D11DeviceContext* context)
    : device_(device), context_(context) {}

CanvasTextureObserver::~CanvasTextureObserver() {
    releaseSlot(originalSlot_);
    releaseSlot(processedSlot_);
    originalSRV_ = nullptr;
    processedSRV_ = nullptr;
}

void CanvasTextureObserver::releaseSlot(TextureSlot& slot) {
    if (slot.srv) {
        slot.srv->Release();
        slot.srv = nullptr;
    }
    if (slot.texture) {
        slot.texture->Release();
        slot.texture = nullptr;
    }
    slot.width = 0;
    slot.height = 0;
}

void CanvasTextureObserver::uploadToSlot(TextureSlot& slot, const ImageBuffer& img) {
    if (!device_ || !context_ || img.empty()) {
        return;
    }

    const int w = img.width();
    const int h = img.height();

    if (!slot.texture || slot.width != w || slot.height != h) {
        releaseSlot(slot);

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = static_cast<UINT>(w);
        desc.Height = static_cast<UINT>(h);
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA initData{};
        initData.pSysMem = img.rawData();
        initData.SysMemPitch = static_cast<UINT>(w * 4);

        if (FAILED(device_->CreateTexture2D(&desc, &initData, &slot.texture)) || !slot.texture) {
            return;
        }

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
        srvDesc.Format = desc.Format;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;

        if (FAILED(device_->CreateShaderResourceView(slot.texture, &srvDesc, &slot.srv)) || !slot.srv) {
            releaseSlot(slot);
            return;
        }

        slot.width = w;
        slot.height = h;
    } else {
        context_->UpdateSubresource(
            slot.texture,
            0,
            nullptr,
            img.rawData(),
            static_cast<UINT>(w * 4),
            0);
    }
}

void CanvasTextureObserver::onDocumentChanged(const DocumentEvent& event) {
    if (event.type == DocumentEventType::ImageLoaded || !originalSRV_) {
        if (event.originalImage && !event.originalImage->empty()) {
            uploadToSlot(originalSlot_, *event.originalImage);
            originalSRV_ = originalSlot_.srv;
        }
    }

    if (event.processedImage && !event.processedImage->empty()) {
        uploadToSlot(processedSlot_, *event.processedImage);
        processedSRV_ = processedSlot_.srv;
        width_ = event.processedImage->width();
        height_ = event.processedImage->height();
        ++uploadCount_;
    }
}

}  // namespace pixelforge
