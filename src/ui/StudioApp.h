#pragma once

#include "../patterns/observer/ImageDocument.h"
#include "ActivityLogObserver.h"
#include "CanvasTextureObserver.h"
#include "HistogramObserver.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

using namespace std;

struct ImFont;
struct ID3D11ShaderResourceView;

namespace pixelforge {

enum class CompareMode {
    Processed,
    SplitWipe,
    SideBySide
};

/// @brief Dear ImGui studio presentation layer styled after the PixelForge warm editorial design system.
class StudioApp {
public:
    StudioApp(
        ImageDocument& document,
        CanvasTextureObserver& canvasObserver,
        HistogramObserver& histogramObserver,
        ActivityLogObserver& logObserver,
        void* hwnd);

    static void applyStudioTheme();
    void setHeaderFont(ImFont* font) { headerFont_ = font; }
    void setMonospaceFont(ImFont* font) { monoFont_ = font; }
    void setLogoTexture(ID3D11ShaderResourceView* srv) { logoSRV_ = srv; }
    void setSkipSplash(bool skip) { showSplash_ = !skip; }

    void renderFrame();

private:
    void updateAnimations(float dt);
    void triggerToast(const string& message, bool isError = false);

    void renderSplashScreen();
    void renderTopToolbar();
    void renderLeftSidebar(float width, float height);
    void renderCenterViewport(float width, float height);
    void renderRightSidebar(float width, float height);

    void renderFilterCatalog();
    void renderFilterStack();
    void renderEnhancementSection();
    void renderExportSection();
    void renderHistogramSection();
    void renderActivityLogSection();

    void renderPatternInspectorModal();
    void renderAsciiPreviewModal();
    void renderToastOverlay();

    ImageDocument& document_;
    CanvasTextureObserver& canvasObserver_;
    HistogramObserver& histogramObserver_;
    ActivityLogObserver& logObserver_;
    void* hwnd_ = nullptr;
    ImFont* headerFont_ = nullptr;
    ImFont* monoFont_ = nullptr;
    ID3D11ShaderResourceView* logoSRV_ = nullptr;

    // Startup splash animation state
    bool showSplash_ = true;
    bool splashExiting_ = false;
    float splashElapsed_ = 0.0f;
    float splashExitAlpha_ = 1.0f;

    // Studio interaction state
    int selectedSampleIdx_ = 0;
    int selectedPresetIdx_ = -1;
    CompareMode compareMode_ = CompareMode::Processed;
    float comparePillAnim_ = 0.0f;
    float splitRatio_ = 0.5f;
    float wipeHandleHoverAnim_ = 0.0f;

    EnhancementType activeEnhancement_ = EnhancementType::None;
    ExportFormat activeExportFormat_ = ExportFormat::PNG;

    bool showPatternInspector_ = false;
    bool showAsciiPreview_ = false;
    string asciiPreviewCache_;

    // Live micro-animation state
    float animTime_ = 0.0f;
    float sessionSeconds_ = 0.0f;
    array<float, 10> filterHoverAnim_{};
    array<float, 10> filterClickFlash_{};
    vector<float> layerToggleAnim_;

    size_t lastUploadCount_ = 0;
    float canvasPulse_ = 0.0f;

    size_t lastLogCount_ = 0;
    float logFlash_ = 0.0f;

    // Smoothly interpolated RGB histogram bins
    array<float, 256> smoothRed_{};
    array<float, 256> smoothGreen_{};
    array<float, 256> smoothBlue_{};
    array<float, 256> smoothLuma_{};
    float smoothShadow_ = 33.0f;
    float smoothMidtone_ = 34.0f;
    float smoothHighlight_ = 33.0f;

    // Floating toast notification state
    string toastMessage_;
    bool toastIsError_ = false;
    float toastTimer_ = 0.0f;
};

}  // namespace pixelforge
