#include "StudioApp.h"
#include "FileDialog.h"
#include "../core/ImageLoader.h"
#include "../patterns/factory/FilterFactory.h"
#include "../patterns/factory/StrategyFactory.h"
#include "../patterns/strategy/ExportStrategies.h"

#include "imgui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace std;

namespace pixelforge {

namespace {

// Warm Editorial Studio Palette (from PixelForge Google Stitch Design System)
constexpr ImU32 kColSurface         = IM_COL32(255, 248, 240, 255);  // #FFF8F0
constexpr ImU32 kColSurfaceBright   = IM_COL32(255, 253, 250, 255);  // #FFFDFA
constexpr ImU32 kColSurfaceCont     = IM_COL32(244, 237, 226, 255);  // #F4EDE2
constexpr ImU32 kColSurfaceHover    = IM_COL32(236, 227, 213, 255);  // #ECE3D5
constexpr ImU32 kColOutlineSoft     = IM_COL32(226, 214, 199, 255);  // #E2D6C7
constexpr ImU32 kColInk             = IM_COL32(31, 26, 23, 255);     // #1F1A17
constexpr ImU32 kColMuted           = IM_COL32(126, 108, 97, 255);   // #7E6C61

constexpr ImU32 kColPrimary         = IM_COL32(135, 60, 10, 255);    // #873C0A
constexpr ImU32 kColPrimaryHover    = IM_COL32(166, 83, 34, 255);    // #A65322
constexpr ImU32 kColSecondary       = IM_COL32(0, 106, 99, 255);     // #006A63
constexpr ImU32 kColSecondarySoft   = IM_COL32(224, 244, 241, 255);
constexpr ImU32 kColTertiary        = IM_COL32(103, 24, 216, 255);   // #6718D8
constexpr ImU32 kColTertiarySoft    = IM_COL32(241, 234, 254, 255);

constexpr ImU32 kColAccentAmber     = IM_COL32(154, 67, 6, 255);     // #9A4306
constexpr ImU32 kColAccentAmberSoft = IM_COL32(250, 236, 222, 255);
constexpr ImU32 kColAccentCyan      = IM_COL32(12, 100, 125, 255);   // #0C647D
constexpr ImU32 kColAccentCyanSoft  = IM_COL32(226, 242, 247, 255);
constexpr ImU32 kColAccentViolet    = IM_COL32(109, 40, 217, 255);   // #6D28D9
constexpr ImU32 kColAccentEmerald   = IM_COL32(4, 108, 78, 255);     // #046C4E
constexpr ImU32 kColAccentEmerSoft  = IM_COL32(226, 245, 238, 255);
constexpr ImU32 kColError           = IM_COL32(186, 26, 26, 255);    // #BA1A1A

float expLerp(float current, float target, float speed, float dt) {
    const float factor = 1.0f - exp(-speed * max(0.0f, dt));
    return current + (target - current) * clamp(factor, 0.0f, 1.0f);
}

ImU32 lerpColorU32(ImU32 a, ImU32 b, float t) {
    const float u = clamp(t, 0.0f, 1.0f);
    const ImVec4 va = ImGui::ColorConvertU32ToFloat4(a);
    const ImVec4 vb = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(
        va.x + (vb.x - va.x) * u,
        va.y + (vb.y - va.y) * u,
        va.z + (vb.z - va.z) * u,
        va.w + (vb.w - va.w) * u));
}

ImU32 withAlpha(ImU32 col, float alpha01) {
    ImVec4 v = ImGui::ColorConvertU32ToFloat4(col);
    v.w = clamp(alpha01, 0.0f, 1.0f);
    return ImGui::ColorConvertFloat4ToU32(v);
}

ImU32 categoryColor(const string& category) {
    if (category == "Color") {
        return kColAccentAmber;
    }
    if (category == "Spatial") {
        return kColAccentCyan;
    }
    return kColAccentViolet;
}

ImVec2 fitAspect(int imgW, int imgH, float maxW, float maxH) {
    if (imgW <= 0 || imgH <= 0 || maxW <= 1.0f || maxH <= 1.0f) {
        return ImVec2(1.0f, 1.0f);
    }
    const float scaleX = maxW / static_cast<float>(imgW);
    const float scaleY = maxH / static_cast<float>(imgH);
    const float scale = min(scaleX, scaleY);
    return ImVec2(
        max(1.0f, static_cast<float>(imgW) * scale),
        max(1.0f, static_cast<float>(imgH) * scale));
}

string formatBytes(size_t bytes) {
    char buf[64]{};
    if (bytes >= 1024 * 1024) {
        snprintf(buf, sizeof(buf), "%.2f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    } else if (bytes >= 1024) {
        snprintf(buf, sizeof(buf), "%.1f KB", static_cast<double>(bytes) / 1024.0);
    } else {
        snprintf(buf, sizeof(buf), "%zu B", bytes);
    }
    return buf;
}

string formatParamValue(const FilterMetadata& meta, float value) {
    char buf[48]{};
    if (meta.minParam < 0.0f && value > 0.5f) {
        snprintf(buf, sizeof(buf), "+%.0f%s", value, meta.paramUnit.c_str());
    } else {
        snprintf(buf, sizeof(buf), "%.0f%s", value, meta.paramUnit.c_str());
    }
    return buf;
}

void drawPillBadge(ImDrawList* dl, ImVec2 pos, const char* text, ImU32 bgCol, ImU32 borderCol, ImU32 textCol) {
    const ImVec2 ts = ImGui::CalcTextSize(text);
    const float padX = 8.0f;
    const float padY = 2.5f;
    const ImVec2 maxPos(pos.x + ts.x + padX * 2.0f, pos.y + ts.y + padY * 2.0f);
    const float radius = (maxPos.y - pos.y) * 0.5f;
    dl->AddRectFilled(pos, maxPos, bgCol, radius);
    dl->AddRect(pos, maxPos, borderCol, radius, 0, 1.0f);
    dl->AddText(ImVec2(pos.x + padX, pos.y + padY), textCol, text);
}

// Draws a pill badge right-aligned on the same row as the previously submitted item
// (typically a section title). Must be called immediately after that title item.
void drawRightAlignedPillBadge(const char* text, ImU32 bgCol, ImU32 borderCol, ImU32 textCol) {
    const ImVec2 ts = ImGui::CalcTextSize(text);
    const float pillW = ts.x + 16.0f;
    const float pillH = ts.y + 5.0f;
    const float rightX = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;

    // Anchor to the title row (the last item), not the cursor, which has already
    // advanced to the next line and would make the badge overlap the content below.
    const ImVec2 titleMin = ImGui::GetItemRectMin();
    const ImVec2 titleMax = ImGui::GetItemRectMax();
    const float gap = 8.0f;

    ImVec2 pos(rightX - pillW, titleMin.y + ((titleMax.y - titleMin.y) - pillH) * 0.5f);
    if (pos.x < titleMax.x + gap) {
        // Not enough room beside the title: put the badge on its own row and reserve
        // layout space for it so following widgets are pushed down instead of covered.
        pos.y = ImGui::GetCursorScreenPos().y;
        ImGui::Dummy(ImVec2(pillW, pillH));
    }
    drawPillBadge(ImGui::GetWindowDrawList(), pos, text, bgCol, borderCol, textCol);
}

void drawVectorHexLogo(ImDrawList* dl, ImVec2 center, float radius, float angleRad) {
    constexpr int kSides = 6;
    ImVec2 outer[kSides];
    ImVec2 inner[kSides];
    for (int i = 0; i < kSides; ++i) {
        const float a = angleRad + static_cast<float>(i) * (3.14159265f / 3.0f);
        outer[i] = ImVec2(center.x + cos(a) * radius, center.y + sin(a) * radius);
        inner[i] = ImVec2(
            center.x + cos(a + 0.45f) * (radius * 0.46f),
            center.y + sin(a + 0.45f) * (radius * 0.46f));
    }
    for (int i = 0; i < kSides; ++i) {
        const int next = (i + 1) % kSides;
        const ImU32 col = (i == 0 || i == 1 || i == 5) ? kColPrimary : kColSecondary;
        dl->AddQuadFilled(outer[i], outer[next], inner[next], inner[i], col);
        dl->AddLine(outer[i], inner[i], kColSurface, 1.2f);
    }
    dl->AddConvexPolyFilled(inner, kSides, kColSurface);
}

void drawSoftShadow(ImDrawList* dl, ImVec2 minPos, ImVec2 maxPos, float rounding, int layers = 4) {
    for (int i = layers; i >= 1; --i) {
        const float expand = static_cast<float>(i) * 3.0f;
        const float yOff = static_cast<float>(i) * 2.2f;
        const int alpha = 10 + (layers - i) * 5;
        dl->AddRectFilled(
            ImVec2(minPos.x - expand, minPos.y - expand * 0.4f + yOff),
            ImVec2(maxPos.x + expand, maxPos.y + expand + yOff),
            IM_COL32(60, 42, 28, alpha),
            rounding + expand * 0.5f);
    }
}

bool drawAnimatedToggle(const char* id, bool* value, float& animState, float dt) {
    const float w = 34.0f;
    const float h = 18.0f;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(w, h));
    if (clicked) {
        *value = !(*value);
    }
    animState = expLerp(animState, *value ? 1.0f : 0.0f, 15.0f, dt);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 trackCol = lerpColorU32(IM_COL32(214, 202, 188, 255), kColPrimary, animState);
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), trackCol, h * 0.5f);

    const float knobR = h * 0.5f - 2.5f;
    const float knobX = pos.x + h * 0.5f + animState * (w - h);
    const float knobY = pos.y + h * 0.5f;
    dl->AddCircleFilled(ImVec2(knobX, knobY + 0.8f), knobR, IM_COL32(0, 0, 0, 32));
    dl->AddCircleFilled(ImVec2(knobX, knobY), knobR, IM_COL32(255, 252, 248, 255));
    return clicked;
}

bool drawTealSlider(const char* id, float* value, float minVal, float maxVal, float width) {
    const float height = 18.0f;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, ImVec2(width, height));

    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    bool changed = false;

    if (active) {
        const float mouseX = ImGui::GetIO().MousePos.x;
        const float t = clamp((mouseX - pos.x) / max(1.0f, width), 0.0f, 1.0f);
        const float newVal = minVal + t * (maxVal - minVal);
        if (abs(newVal - *value) > 0.0001f) {
            *value = newVal;
            changed = true;
        }
    }

    const float norm = (maxVal > minVal) ? clamp((*value - minVal) / (maxVal - minVal), 0.0f, 1.0f) : 0.0f;
    const float midY = pos.y + height * 0.5f;
    const float trackH = 5.0f;
    const float fillX = pos.x + norm * width;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(
        ImVec2(pos.x, midY - trackH * 0.5f),
        ImVec2(pos.x + width, midY + trackH * 0.5f),
        IM_COL32(226, 217, 205, 255),
        trackH * 0.5f);

    if (fillX > pos.x + 1.0f) {
        dl->AddRectFilled(
            ImVec2(pos.x, midY - trackH * 0.5f),
            ImVec2(fillX, midY + trackH * 0.5f),
            active ? kColAccentCyan : kColSecondary,
            trackH * 0.5f);
    }

    const float knobR = active ? 7.2f : (hovered ? 6.5f : 5.6f);
    if (hovered || active) {
        dl->AddCircleFilled(ImVec2(fillX, midY), knobR + 3.5f, withAlpha(kColSecondary, 0.16f));
    }
    dl->AddCircleFilled(ImVec2(fillX, midY + 1.0f), knobR, IM_COL32(40, 30, 20, 40));
    dl->AddCircleFilled(ImVec2(fillX, midY), knobR, kColSecondary);
    dl->AddCircleFilled(ImVec2(fillX, midY), knobR * 0.45f, kColSurfaceBright);
    return changed;
}

void drawDotGridBackground(ImDrawList* dl, ImVec2 minPos, ImVec2 maxPos, float time) {
    dl->AddRectFilled(minPos, maxPos, kColSurface);
    constexpr float kStep = 24.0f;
    const float driftX = fmod(time * 4.0f, kStep);
    const float driftY = fmod(time * 2.5f, kStep);
    dl->PushClipRect(minPos, maxPos, true);
    for (float y = minPos.y - kStep + driftY; y < maxPos.y + kStep; y += kStep) {
        for (float x = minPos.x - kStep + driftX; x < maxPos.x + kStep; x += kStep) {
            dl->AddCircleFilled(ImVec2(x, y), 1.15f, IM_COL32(180, 162, 144, 58));
        }
    }
    dl->PopClipRect();
}

}  // namespace

StudioApp::StudioApp(
    ImageDocument& document,
    CanvasTextureObserver& canvasObserver,
    HistogramObserver& histogramObserver,
    ActivityLogObserver& logObserver,
    void* hwnd)
    : document_(document),
      canvasObserver_(canvasObserver),
      histogramObserver_(histogramObserver),
      logObserver_(logObserver),
      hwnd_(hwnd) {}

void StudioApp::applyStudioTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(12.0f, 10.0f);
    style.FramePadding = ImVec2(10.0f, 6.0f);
    style.ItemSpacing = ImVec2(8.0f, 7.0f);
    style.ScrollbarSize = 10.0f;
    style.WindowRounding = 10.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 8.0f;
    style.PopupRounding = 10.0f;
    style.GrabRounding = 6.0f;
    style.TabRounding = 8.0f;
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                 = ImVec4(0.122f, 0.102f, 0.090f, 1.00f);  // #1F1A17
    c[ImGuiCol_TextDisabled]         = ImVec4(0.494f, 0.424f, 0.380f, 1.00f);  // #7E6C61
    c[ImGuiCol_WindowBg]             = ImVec4(1.000f, 0.973f, 0.941f, 1.00f);  // #FFF8F0
    c[ImGuiCol_ChildBg]              = ImVec4(1.000f, 0.988f, 0.973f, 1.00f);  // #FFFCF8
    c[ImGuiCol_PopupBg]              = ImVec4(1.000f, 0.980f, 0.957f, 0.99f);
    c[ImGuiCol_Border]               = ImVec4(0.886f, 0.839f, 0.780f, 1.00f);  // #E2D6C7
    c[ImGuiCol_FrameBg]              = ImVec4(0.957f, 0.929f, 0.886f, 1.00f);  // #F4EDE2
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.925f, 0.890f, 0.835f, 1.00f);
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.894f, 0.851f, 0.788f, 1.00f);
    c[ImGuiCol_TitleBg]              = ImVec4(0.957f, 0.929f, 0.886f, 1.00f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.957f, 0.929f, 0.886f, 1.00f);
    c[ImGuiCol_Button]               = ImVec4(0.957f, 0.929f, 0.886f, 1.00f);
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.918f, 0.878f, 0.820f, 1.00f);
    c[ImGuiCol_ButtonActive]         = ImVec4(0.878f, 0.827f, 0.757f, 1.00f);
    c[ImGuiCol_Header]               = ImVec4(0.957f, 0.929f, 0.886f, 1.00f);
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.918f, 0.878f, 0.820f, 1.00f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.529f, 0.235f, 0.039f, 0.22f);
    c[ImGuiCol_SliderGrab]           = ImVec4(0.000f, 0.416f, 0.388f, 1.00f);  // #006A63
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.047f, 0.392f, 0.490f, 1.00f);
    c[ImGuiCol_CheckMark]            = ImVec4(0.529f, 0.235f, 0.039f, 1.00f);  // #873C0A
    c[ImGuiCol_Separator]            = ImVec4(0.898f, 0.855f, 0.800f, 1.00f);
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0.976f, 0.953f, 0.922f, 0.60f);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(0.816f, 0.757f, 0.690f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.651f, 0.576f, 0.506f, 1.00f);
    c[ImGuiCol_ModalWindowDimBg]     = ImVec4(0.180f, 0.141f, 0.114f, 0.38f);
}

void StudioApp::triggerToast(const string& message, bool isError) {
    toastMessage_ = message;
    toastIsError_ = isError;
    toastTimer_ = 3.2f;
}

void StudioApp::updateAnimations(float dt) {
    const float safeDt = clamp(dt, 0.001f, 0.05f);
    animTime_ += safeDt;
    sessionSeconds_ += safeDt;

    if (showSplash_) {
        splashElapsed_ += safeDt;
        if (splashExiting_) {
            splashExitAlpha_ = max(0.0f, splashExitAlpha_ - safeDt * 3.8f);
            if (splashExitAlpha_ <= 0.01f) {
                showSplash_ = false;
                splashExiting_ = false;
            }
        }
    }

    comparePillAnim_ = expLerp(comparePillAnim_, static_cast<float>(compareMode_), 14.0f, safeDt);

    for (size_t i = 0; i < filterClickFlash_.size(); ++i) {
        if (filterClickFlash_[i] > 0.0f) {
            filterClickFlash_[i] = max(0.0f, filterClickFlash_[i] - safeDt * 2.8f);
        }
    }

    if (canvasObserver_.uploadCount() != lastUploadCount_) {
        lastUploadCount_ = canvasObserver_.uploadCount();
        canvasPulse_ = 1.0f;
    }
    if (canvasPulse_ > 0.0f) {
        canvasPulse_ = max(0.0f, canvasPulse_ - safeDt * 2.2f);
    }

    if (logObserver_.notificationCount() != lastLogCount_) {
        lastLogCount_ = logObserver_.notificationCount();
        logFlash_ = 1.0f;
    }
    if (logFlash_ > 0.0f) {
        logFlash_ = max(0.0f, logFlash_ - safeDt * 1.4f);
    }

    if (toastTimer_ > 0.0f) {
        toastTimer_ = max(0.0f, toastTimer_ - safeDt);
    }

    // Smoothly morph RGB histogram curves at 60 FPS
    const auto& rBins = histogramObserver_.redBins();
    const auto& gBins = histogramObserver_.greenBins();
    const auto& bBins = histogramObserver_.blueBins();
    const auto& lBins = histogramObserver_.lumaBins();
    for (int i = 0; i < 256; ++i) {
        smoothRed_[i]   = expLerp(smoothRed_[i], rBins[i], 13.0f, safeDt);
        smoothGreen_[i] = expLerp(smoothGreen_[i], gBins[i], 13.0f, safeDt);
        smoothBlue_[i]  = expLerp(smoothBlue_[i], bBins[i], 13.0f, safeDt);
        smoothLuma_[i]  = expLerp(smoothLuma_[i], lBins[i], 13.0f, safeDt);
    }
    smoothShadow_    = expLerp(smoothShadow_, histogramObserver_.shadowPct(), 10.0f, safeDt);
    smoothMidtone_   = expLerp(smoothMidtone_, histogramObserver_.midtonePct(), 10.0f, safeDt);
    smoothHighlight_ = expLerp(smoothHighlight_, histogramObserver_.highlightPct(), 10.0f, safeDt);
}

void StudioApp::renderFrame() {
    updateAnimations(ImGui::GetIO().DeltaTime);

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);

    constexpr ImGuiWindowFlags kRootFlags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("PixelForgeStudioRoot", nullptr, kRootFlags);
    ImGui::PopStyleVar(2);

    if (showSplash_) {
        renderSplashScreen();
        ImGui::End();
        return;
    }

    renderTopToolbar();
    ImGui::Spacing();

    const float availW = ImGui::GetContentRegionAvail().x;
    const float availH = ImGui::GetContentRegionAvail().y;
    const float leftW = min(308.0f, availW * 0.24f);
    const float rightW = min(334.0f, availW * 0.26f);
    const float centerW = max(280.0f, availW - leftW - rightW - 18.0f);

    renderLeftSidebar(leftW, availH);
    ImGui::SameLine(0.0f, 9.0f);
    renderCenterViewport(centerW, availH);
    ImGui::SameLine(0.0f, 9.0f);
    renderRightSidebar(rightW, availH);

    if (showPatternInspector_) {
        renderPatternInspectorModal();
    }
    if (showAsciiPreview_) {
        renderAsciiPreviewModal();
    }
    if (toastTimer_ > 0.0f) {
        renderToastOverlay();
    }

    ImGui::End();
}

void StudioApp::renderSplashScreen() {
    const ImVec2 winPos = ImGui::GetWindowPos();
    const ImVec2 winSize = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    drawDotGridBackground(dl, winPos, ImVec2(winPos.x + winSize.x, winPos.y + winSize.y), animTime_);

    const float enterT = clamp(splashElapsed_ / 0.45f, 0.0f, 1.0f);
    const float easeOut = 1.0f - pow(1.0f - enterT, 3.0f);
    const float alpha = easeOut * splashExitAlpha_;

    const float cardW = 560.0f;
    const float cardH = 355.0f;
    const float slideOffset = (1.0f - easeOut) * 22.0f;
    const ImVec2 cardMin(
        winPos.x + (winSize.x - cardW) * 0.5f,
        winPos.y + (winSize.y - cardH) * 0.5f + slideOffset);
    const ImVec2 cardMax(cardMin.x + cardW, cardMin.y + cardH);

    drawSoftShadow(dl, cardMin, cardMax, 16.0f, 5);
    dl->AddRectFilled(cardMin, cardMax, withAlpha(kColSurfaceBright, alpha), 16.0f);
    dl->AddRect(cardMin, cardMax, withAlpha(kColOutlineSoft, alpha), 16.0f, 0, 1.2f);

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    ImGui::SetCursorScreenPos(ImVec2(cardMin.x + 26.0f, cardMin.y + 24.0f));
    ImGui::BeginChild("SplashCardContent", ImVec2(cardW - 52.0f, cardH - 48.0f), false, ImGuiWindowFlags_NoScrollbar);

    // Header: Logo + Brand + Version badge
    const ImVec2 logoPos = ImGui::GetCursorScreenPos();
    const float logoSize = 54.0f;
    ImDrawList* cdl = ImGui::GetWindowDrawList();
    cdl->AddRectFilled(logoPos, ImVec2(logoPos.x + logoSize, logoPos.y + logoSize), kColSurfaceCont, 12.0f);
    cdl->AddRect(logoPos, ImVec2(logoPos.x + logoSize, logoPos.y + logoSize), kColOutlineSoft, 12.0f);
    if (logoSRV_) {
        const ImTextureID logoTex = static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(logoSRV_));
        cdl->AddImageRounded(
            logoTex,
            ImVec2(logoPos.x + 3.0f, logoPos.y + 3.0f),
            ImVec2(logoPos.x + logoSize - 3.0f, logoPos.y + logoSize - 3.0f),
            ImVec2(0.0f, 0.0f),
            ImVec2(1.0f, 1.0f),
            IM_COL32(255, 255, 255, static_cast<int>(255 * alpha)),
            10.0f);
    } else {
        drawVectorHexLogo(
            cdl,
            ImVec2(logoPos.x + logoSize * 0.5f, logoPos.y + logoSize * 0.5f),
            20.0f,
            animTime_ * 0.6f);
    }

    ImGui::SetCursorScreenPos(ImVec2(logoPos.x + logoSize + 14.0f, logoPos.y + 4.0f));
    ImGui::BeginGroup();
    if (headerFont_) {
        ImGui::PushFont(headerFont_);
    }
    ImGui::TextUnformatted("PIXELFORGE");
    if (headerFont_) {
        ImGui::PopFont();
    }
    ImGui::TextDisabled("Live Non-Destructive Photo & Filter Studio");
    ImGui::EndGroup();

    const float pulse = 0.55f + 0.45f * sin(animTime_ * 3.8f);
    const ImVec2 badgePos(cardMax.x - 26.0f - 68.0f, logoPos.y + 10.0f);
    drawPillBadge(cdl, badgePos, "  v2.4", kColAccentEmerSoft, withAlpha(kColAccentEmerald, 0.45f), kColAccentEmerald);
    cdl->AddCircleFilled(ImVec2(badgePos.x + 11.0f, badgePos.y + 10.5f), 3.2f, withAlpha(kColAccentEmerald, pulse));

    ImGui::SetCursorScreenPos(ImVec2(logoPos.x, logoPos.y + logoSize + 18.0f));

    // Animated progress bar (0% -> 100% over 1.35s)
    const float rawProg = clamp(splashElapsed_ / 1.35f, 0.0f, 1.0f);
    const float progress = 1.0f - pow(1.0f - rawProg, 2.4f);
    const char* statusText = (progress >= 0.99f)
                                 ? "All studio modules ready"
                                 : (progress > 0.65f ? "Subscribing live telemetry views..."
                                                     : "Mounting non-destructive filter pipeline...");
    ImGui::TextUnformatted(statusText);
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 36.0f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColPrimary), "%.0f%%", progress * 100.0f);

    const ImVec2 barPos = ImGui::GetCursorScreenPos();
    const float barW = ImGui::GetContentRegionAvail().x;
    const float barH = 6.0f;
    cdl->AddRectFilled(barPos, ImVec2(barPos.x + barW, barPos.y + barH), kColSurfaceCont, 3.0f);
    if (progress > 0.01f) {
        const float fillW = barW * progress;
        cdl->AddRectFilledMultiColor(
            barPos,
            ImVec2(barPos.x + fillW, barPos.y + barH),
            kColPrimary,
            kColSecondary,
            kColSecondary,
            kColPrimary);
    }
    ImGui::Dummy(ImVec2(barW, barH + 12.0f));

    // 2x2 staggered module readiness cards
    struct ModuleCard {
        const char* title;
        const char* badge;
        const char* detail;
        ImU32 badgeBg;
        ImU32 badgeFg;
        float threshold;
    };
    const ModuleCard cards[4] = {
        {"Filter Catalog",   "FACTORY",   "10 filter prototypes ready",    kColAccentAmberSoft, kColAccentAmber,   0.20f},
        {"Pipeline Stack",   "DECORATOR", "Non-destructive buffer active", kColAccentCyanSoft,  kColAccentCyan,    0.45f},
        {"Codecs & Kernels", "STRATEGY",  "4 codecs & 4 kernels ready",    kColTertiarySoft,    kColTertiary,      0.70f},
        {"Live Telemetry",   "OBSERVER",  "3 views subscribed",            kColAccentEmerSoft,  kColAccentEmerald, 0.90f}
    };

    const float halfW = (ImGui::GetContentRegionAvail().x - 10.0f) * 0.5f;
    for (int i = 0; i < 4; ++i) {
        if (i % 2 == 1) {
            ImGui::SameLine(0.0f, 10.0f);
        }
        const float cardReveal = clamp((progress - cards[i].threshold + 0.18f) / 0.18f, 0.25f, 1.0f);
        const bool ready = progress >= cards[i].threshold;

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha * cardReveal);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(kColSurface));
        ImGui::BeginChild(cards[i].title, ImVec2(halfW, 60.0f), true, ImGuiWindowFlags_NoScrollbar);
        ImGui::TextUnformatted(cards[i].title);
        drawRightAlignedPillBadge(cards[i].badge, cards[i].badgeBg, withAlpha(cards[i].badgeFg, 0.35f), cards[i].badgeFg);
        ImGui::Spacing();
        const ImVec4 checkCol = ImGui::ColorConvertU32ToFloat4(ready ? kColAccentEmerald : kColMuted);
        ImGui::TextColored(checkCol, "%s %s", ready ? "[OK]" : "...", cards[i].detail);
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("DirectX 11  |  800x500 preview ready");

    const float enterBtnW = 136.0f;
    ImGui::SameLine(max(0.0f, ImGui::GetWindowContentRegionMax().x - enterBtnW));
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(kColPrimary));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(kColPrimaryHover));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::ColorConvertU32ToFloat4(kColPrimary));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 250, 244, 255));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 16.0f);
    if (ImGui::Button("Enter Studio", ImVec2(enterBtnW, 32.0f))) {
        splashExiting_ = true;
    }
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void StudioApp::renderTopToolbar() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(kColSurfaceBright));
    ImGui::BeginChild("TopToolbar", ImVec2(0.0f, 52.0f), true, ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleColor();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 logoPos = ImGui::GetCursorScreenPos();
    const float iconSize = 28.0f;
    if (logoSRV_) {
        const ImTextureID logoTex = static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(logoSRV_));
        dl->AddImageRounded(
            logoTex,
            ImVec2(logoPos.x, logoPos.y + 1.0f),
            ImVec2(logoPos.x + iconSize, logoPos.y + 1.0f + iconSize),
            ImVec2(0.0f, 0.0f),
            ImVec2(1.0f, 1.0f),
            IM_COL32_WHITE,
            6.0f);
    } else {
        drawVectorHexLogo(
            dl,
            ImVec2(logoPos.x + iconSize * 0.5f, logoPos.y + iconSize * 0.5f + 1.0f),
            12.5f,
            animTime_ * 0.35f);
    }
    ImGui::Dummy(ImVec2(iconSize, iconSize));
    ImGui::SameLine(0.0f, 8.0f);

    ImGui::AlignTextToFramePadding();
    if (headerFont_) {
        ImGui::PushFont(headerFont_);
    }
    ImGui::TextUnformatted("PIXELFORGE");
    if (headerFont_) {
        ImGui::PopFont();
    }

    ImGui::SameLine(0.0f, 8.0f);
    const ImVec2 livePos = ImGui::GetCursorScreenPos();
    const float pulse = 0.50f + 0.50f * sin(animTime_ * 4.0f);
    drawPillBadge(dl, ImVec2(livePos.x, livePos.y + 3.0f), "  LIVE", kColAccentEmerSoft, withAlpha(kColAccentEmerald, 0.45f), kColAccentEmerald);
    dl->AddCircleFilled(ImVec2(livePos.x + 11.0f, livePos.y + 13.5f), 3.2f, withAlpha(kColAccentEmerald, pulse));
    ImGui::Dummy(ImVec2(64.0f, 24.0f));

    ImGui::SameLine(0.0f, 14.0f);
    if (ImGui::Button("Open Image...")) {
        string path;
        if (FileDialog::openImageFile(hwnd_, path)) {
            ImageBuffer loaded;
            string err;
            if (ImageLoader::loadFromFile(path, loaded, err)) {
                const size_t slash = path.find_last_of("\\/");
                const string shortName = (slash == string::npos) ? path : path.substr(slash + 1);
                document_.setBaseImage(move(loaded), shortName);
                selectedPresetIdx_ = -1;
                triggerToast("Loaded " + shortName, false);
            } else {
                triggerToast(err, true);
            }
        }
    }

    ImGui::SameLine();
    ImGui::SetNextItemWidth(175.0f);
    const auto samples = ImageLoader::getSampleNames();
    const string sampleLabel = "Scene: " +
        ((selectedSampleIdx_ >= 0 && selectedSampleIdx_ < static_cast<int>(samples.size()))
             ? samples[selectedSampleIdx_]
             : string("Sample"));
    if (ImGui::BeginCombo("##SampleCombo", sampleLabel.c_str())) {
        for (int i = 0; i < static_cast<int>(samples.size()); ++i) {
            if (ImGui::Selectable(samples[i].c_str(), i == selectedSampleIdx_)) {
                selectedSampleIdx_ = i;
                document_.setBaseImage(ImageLoader::generateSample(samples[i]), samples[i]);
                triggerToast("Loaded scene: " + samples[i], false);
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    ImGui::SetNextItemWidth(162.0f);
    const auto presets = FilterFactory::getPresetNames();
    const string presetLabel = (selectedPresetIdx_ >= 0 && selectedPresetIdx_ < static_cast<int>(presets.size()))
                                        ? ("Preset: " + presets[selectedPresetIdx_])
                                        : "Preset: None";
    if (ImGui::BeginCombo("##PresetCombo", presetLabel.c_str())) {
        for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
            if (ImGui::Selectable(presets[i].c_str(), i == selectedPresetIdx_)) {
                selectedPresetIdx_ = i;
                document_.applyPreset(presets[i]);
                triggerToast("Applied preset: " + presets[i], false);
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
        selectedPresetIdx_ = -1;
        activeEnhancement_ = EnhancementType::None;
        document_.clearFilters();
        triggerToast("Pipeline reset to original image.", false);
    }

    // Animated segmented Compare Mode pill
    ImGui::SameLine(0.0f, 16.0f);
    const ImVec2 segPos = ImGui::GetCursorScreenPos();
    const float segW = 246.0f;
    const float segH = 30.0f;
    const float tabW = segW / 3.0f;
    dl->AddRectFilled(segPos, ImVec2(segPos.x + segW, segPos.y + segH), kColSurfaceCont, segH * 0.5f);
    dl->AddRect(segPos, ImVec2(segPos.x + segW, segPos.y + segH), kColOutlineSoft, segH * 0.5f);

    const float pillX = segPos.x + 2.0f + comparePillAnim_ * tabW;
    dl->AddRectFilled(
        ImVec2(pillX, segPos.y + 2.0f),
        ImVec2(pillX + tabW - 4.0f, segPos.y + segH - 2.0f),
        kColPrimary,
        (segH - 4.0f) * 0.5f);

    const char* segLabels[3] = {"Processed", "Split Wipe", "Side-by-Side"};
    for (int i = 0; i < 3; ++i) {
        ImGui::SetCursorScreenPos(ImVec2(segPos.x + i * tabW, segPos.y));
        string btnId = "##SegMode" + to_string(i);
        if (ImGui::InvisibleButton(btnId.c_str(), ImVec2(tabW, segH))) {
            compareMode_ = static_cast<CompareMode>(i);
        }
        const ImVec2 ts = ImGui::CalcTextSize(segLabels[i]);
        const ImVec2 textPos(
            segPos.x + i * tabW + (tabW - ts.x) * 0.5f,
            segPos.y + (segH - ts.y) * 0.5f);
        const float activeDist = clamp(1.0f - abs(comparePillAnim_ - static_cast<float>(i)), 0.0f, 1.0f);
        const ImU32 txtCol = lerpColorU32(kColMuted, IM_COL32(255, 250, 244, 255), activeDist);
        dl->AddText(textPos, txtCol, segLabels[i]);
    }

    // Right-aligned Burnt Sienna Pattern Inspector button
    const float inspectorW = 148.0f;
    const float rightEdge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    ImGui::SetCursorScreenPos(ImVec2(max(segPos.x + segW + 10.0f, rightEdge - inspectorW), segPos.y));
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(kColPrimary));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(kColPrimaryHover));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::ColorConvertU32ToFloat4(kColPrimary));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 250, 244, 255));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 15.0f);
    if (ImGui::Button("Pattern Inspector", ImVec2(inspectorW, segH))) {
        showPatternInspector_ = true;
    }
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);

    ImGui::EndChild();
}

void StudioApp::renderLeftSidebar(float width, float height) {
    ImGui::BeginChild("LeftSidebar", ImVec2(width, height), false);

    const float catalogH = max(245.0f, height * 0.45f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(kColSurfaceBright));
    ImGui::BeginChild("CatalogCard", ImVec2(0.0f, catalogH), true);
    renderFilterCatalog();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::BeginChild("StackCard", ImVec2(0.0f, 0.0f), true);
    renderFilterStack();
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::EndChild();
}

void StudioApp::renderFilterCatalog() {
    ImGui::TextUnformatted("Filter Catalog");
    drawRightAlignedPillBadge("FACTORY", kColAccentAmberSoft, withAlpha(kColAccentAmber, 0.35f), kColAccentAmber);
    ImGui::Separator();

    const auto& catalog = FilterFactory::getCatalog();
    const array<const char*, 3> categories = {"Color", "Spatial", "Overlay"};
    const float btnWidth = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
    const float btnHeight = 30.0f;
    const float dt = ImGui::GetIO().DeltaTime;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    for (const char* cat : categories) {
        const ImU32 catCol = categoryColor(cat);
        ImGui::Spacing();
        const ImVec2 dotPos = ImGui::GetCursorScreenPos();
        dl->AddCircleFilled(ImVec2(dotPos.x + 4.0f, dotPos.y + 7.5f), 3.0f, catCol);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 12.0f);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColMuted), "%s", cat);

        int col = 0;
        for (size_t idx = 0; idx < catalog.size(); ++idx) {
            const auto& meta = catalog[idx];
            if (meta.category != cat) {
                continue;
            }
            if (col % 2 == 1) {
                ImGui::SameLine(0.0f, 8.0f);
            }

            const ImVec2 pos = ImGui::GetCursorScreenPos();
            string btnId = "##FilterTile_" + meta.name;
            const bool clicked = ImGui::InvisibleButton(btnId.c_str(), ImVec2(btnWidth, btnHeight));
            const bool hovered = ImGui::IsItemHovered();

            if (idx < filterHoverAnim_.size()) {
                filterHoverAnim_[idx] = expLerp(filterHoverAnim_[idx], hovered ? 1.0f : 0.0f, 14.0f, dt);
            }
            const float hoverT = (idx < filterHoverAnim_.size()) ? filterHoverAnim_[idx] : 0.0f;
            const float flashT = (idx < filterClickFlash_.size()) ? filterClickFlash_[idx] : 0.0f;

            ImU32 bg = lerpColorU32(kColSurfaceCont, kColSurfaceHover, hoverT);
            if (flashT > 0.01f) {
                bg = lerpColorU32(bg, withAlpha(catCol, 0.25f), flashT);
            }
            const ImU32 border = lerpColorU32(kColOutlineSoft, catCol, max(hoverT * 0.65f, flashT));

            dl->AddRectFilled(pos, ImVec2(pos.x + btnWidth, pos.y + btnHeight), bg, 7.0f);
            dl->AddRect(pos, ImVec2(pos.x + btnWidth, pos.y + btnHeight), border, 7.0f, 0, 1.0f);
            // Left vertical category accent bar
            dl->AddRectFilled(
                ImVec2(pos.x + 4.0f, pos.y + 6.0f),
                ImVec2(pos.x + 7.5f, pos.y + btnHeight - 6.0f),
                catCol,
                2.0f);
            const ImVec2 ts = ImGui::CalcTextSize(meta.name.c_str());
            dl->AddText(ImVec2(pos.x + 14.0f, pos.y + (btnHeight - ts.y) * 0.5f), kColInk, meta.name.c_str());

            if (hovered) {
                ImGui::SetTooltip(
                    "%s\nDefault %s: %s",
                    meta.description.c_str(),
                    meta.paramLabel.c_str(),
                    formatParamValue(meta, meta.defaultParam).c_str());
            }

            if (clicked) {
                selectedPresetIdx_ = -1;
                document_.addFilter(meta.type);
                if (idx < filterClickFlash_.size()) {
                    filterClickFlash_[idx] = 1.0f;
                }
            }
            ++col;
        }
    }
}

void StudioApp::renderFilterStack() {
    const auto& layers = document_.layers();
    ImGui::TextUnformatted("Active Filter Stack");
    drawRightAlignedPillBadge("DECORATOR", kColAccentCyanSoft, withAlpha(kColAccentCyan, 0.35f), kColAccentCyan);
    ImGui::Separator();

    if (layers.empty()) {
        ImGui::Spacing();
        ImGui::TextDisabled("No filter decorators attached yet.\nClick any filter above or pick a preset.");
        return;
    }

    if (layerToggleAnim_.size() != layers.size()) {
        layerToggleAnim_.resize(layers.size());
        for (size_t i = 0; i < layers.size(); ++i) {
            layerToggleAnim_[i] = layers[i].enabled ? 1.0f : 0.0f;
        }
    }

    const float dt = ImGui::GetIO().DeltaTime;

    for (size_t i = 0; i < layers.size(); ++i) {
        const auto& spec = layers[i];
        const auto& meta = FilterFactory::getMetadata(spec.type);
        const ImU32 catCol = categoryColor(meta.category);

        ImGui::PushID(static_cast<int>(i));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(kColSurface));
        ImGui::BeginChild("LayerBox", ImVec2(0.0f, 76.0f), true, ImGuiWindowFlags_NoScrollbar);
        ImGui::PopStyleColor();

        // Category left stripe
        const ImVec2 boxMin = ImGui::GetWindowPos();
        const ImVec2 boxSize = ImGui::GetWindowSize();
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(boxMin.x + 1.0f, boxMin.y + 8.0f),
            ImVec2(boxMin.x + 4.5f, boxMin.y + boxSize.y - 8.0f),
            spec.enabled ? catCol : kColOutlineSoft,
            2.0f);

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.0f);
        bool enabled = spec.enabled;
        if (drawAnimatedToggle("##EnabledToggle", &enabled, layerToggleAnim_[i], dt)) {
            document_.setFilterEnabled(i, enabled);
        }

        ImGui::SameLine(0.0f, 8.0f);
        ImGui::Text("%zu. %s", i + 1, meta.name.c_str());

        // Compact right-aligned reorder & delete controls
        // Measure the real width of the three SmallButtons (text + horizontal frame padding)
        // plus the 4px gaps between them, so the group never spills past the card edge.
        const float titleEndX = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;
        const float btnPadX = ImGui::GetStyle().FramePadding.x * 2.0f;
        const float ctrlW = ImGui::CalcTextSize("^").x + ImGui::CalcTextSize("v").x + ImGui::CalcTextSize("x").x
                          + btnPadX * 3.0f + 4.0f * 2.0f;
        ImGui::SameLine(max(titleEndX + 8.0f, ImGui::GetWindowContentRegionMax().x - ctrlW));
        ImGui::BeginDisabled(i == 0);
        if (ImGui::SmallButton("^")) {
            document_.moveFilterUp(i);
            ImGui::EndDisabled();
            ImGui::EndChild();
            ImGui::PopID();
            break;
        }
        ImGui::EndDisabled();

        ImGui::SameLine(0.0f, 4.0f);
        ImGui::BeginDisabled(i + 1 >= layers.size());
        if (ImGui::SmallButton("v")) {
            document_.moveFilterDown(i);
            ImGui::EndDisabled();
            ImGui::EndChild();
            ImGui::PopID();
            break;
        }
        ImGui::EndDisabled();

        ImGui::SameLine(0.0f, 4.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(kColError));
        if (ImGui::SmallButton("x")) {
            document_.removeFilter(i);
            ImGui::PopStyleColor();
            ImGui::EndChild();
            ImGui::PopID();
            break;
        }
        ImGui::PopStyleColor();

        // Row 2: Parameter label + custom sleek teal slider + exact formatted value
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.0f);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColMuted), "%s", meta.paramLabel.c_str());

        const string valStr = formatParamValue(meta, spec.param);
        const float valW = ImGui::CalcTextSize(valStr.c_str()).x;
        const float labelEndX = ImGui::GetCursorPosX() + 64.0f;
        const float maxRightX = ImGui::GetWindowContentRegionMax().x;
        const float sliderW = max(60.0f, maxRightX - labelEndX - valW - 14.0f);

        ImGui::SameLine(labelEndX);
        float param = spec.param;
        if (drawTealSlider("##ParamSlider", &param, meta.minParam, meta.maxParam, sliderW)) {
            document_.setFilterParam(i, param);
        }

        ImGui::SameLine(maxRightX - valW);
        ImGui::TextUnformatted(valStr.c_str());

        ImGui::EndChild();
        ImGui::PopID();
    }
}

void StudioApp::renderCenterViewport(float width, float height) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(255, 255, 255, 255));
    ImGui::BeginChild("CenterViewport", ImVec2(width, height), true, ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleColor();

    const float footerH = 44.0f;
    const float splitBarH = (compareMode_ == CompareMode::SplitWipe) ? 26.0f : 0.0f;
    const float canvasH = max(140.0f, ImGui::GetContentRegionAvail().y - footerH - splitBarH);
    const float canvasW = ImGui::GetContentRegionAvail().x;
    const float dt = ImGui::GetIO().DeltaTime;

    ImGui::BeginChild("CanvasArea", ImVec2(canvasW, canvasH), false, ImGuiWindowFlags_NoScrollbar);
    const ImVec2 areaPos = ImGui::GetCursorScreenPos();
    const ImVec2 areaSize = ImGui::GetContentRegionAvail();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(areaPos, ImVec2(areaPos.x + areaSize.x, areaPos.y + areaSize.y), IM_COL32(255, 255, 255, 255));

    const int imgW = canvasObserver_.imageWidth();
    const int imgH = canvasObserver_.imageHeight();
    const ImTextureID origTex = static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(canvasObserver_.originalSRV()));
    const ImTextureID procTex = static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(canvasObserver_.processedSRV()));

    if (imgW > 0 && imgH > 0 && canvasObserver_.processedSRV() != nullptr) {
        if (compareMode_ == CompareMode::Processed) {
            const ImVec2 fitted = fitAspect(imgW, imgH, areaSize.x - 40.0f, areaSize.y - 40.0f);
            const ImVec2 pos(
                areaPos.x + (areaSize.x - fitted.x) * 0.5f,
                areaPos.y + (areaSize.y - fitted.y) * 0.5f);
            const ImVec2 endPos(pos.x + fitted.x, pos.y + fitted.y);

            drawSoftShadow(dl, pos, endPos, 10.0f, 5);
            dl->AddImageRounded(procTex, pos, endPos, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32_WHITE, 10.0f);
            dl->AddRect(pos, endPos, kColOutlineSoft, 10.0f, 0, 1.2f);
            if (canvasPulse_ > 0.01f) {
                dl->AddRect(
                    ImVec2(pos.x - 1.5f, pos.y - 1.5f),
                    ImVec2(endPos.x + 1.5f, endPos.y + 1.5f),
                    withAlpha(kColSecondary, canvasPulse_ * 0.65f),
                    11.0f,
                    0,
                    2.5f);
            }
        } else if (compareMode_ == CompareMode::SplitWipe && canvasObserver_.originalSRV() != nullptr) {
            const ImVec2 fitted = fitAspect(imgW, imgH, areaSize.x - 40.0f, areaSize.y - 40.0f);
            const ImVec2 pos(
                areaPos.x + (areaSize.x - fitted.x) * 0.5f,
                areaPos.y + (areaSize.y - fitted.y) * 0.5f);
            const ImVec2 endPos(pos.x + fitted.x, pos.y + fitted.y);
            const float splitX = pos.x + fitted.x * splitRatio_;

            drawSoftShadow(dl, pos, endPos, 10.0f, 5);
            if (splitRatio_ > 0.005f) {
                dl->AddImage(
                    origTex,
                    pos,
                    ImVec2(splitX, endPos.y),
                    ImVec2(0.0f, 0.0f),
                    ImVec2(splitRatio_, 1.0f));
            }
            if (splitRatio_ < 0.995f) {
                dl->AddImage(
                    procTex,
                    ImVec2(splitX, pos.y),
                    endPos,
                    ImVec2(splitRatio_, 0.0f),
                    ImVec2(1.0f, 1.0f));
            }

            dl->AddRect(pos, endPos, kColOutlineSoft, 4.0f, 0, 1.2f);
            dl->AddLine(ImVec2(splitX, pos.y), ImVec2(splitX, endPos.y), kColSecondary, 2.5f);

            // Frosted light pills for ORIGINAL / PROCESSED
            drawPillBadge(dl, ImVec2(pos.x + 12.0f, pos.y + 12.0f), "ORIGINAL", IM_COL32(255, 250, 244, 225), kColOutlineSoft, kColInk);
            drawPillBadge(dl, ImVec2(endPos.x - 92.0f, pos.y + 12.0f), "PROCESSED", IM_COL32(255, 250, 244, 225), kColSecondary, kColSecondary);

            // Interactive drag area + glowing circular < > handle
            ImGui::SetCursorScreenPos(pos);
            ImGui::InvisibleButton("##WipeDrag", fitted);
            const bool wipeHover = ImGui::IsItemHovered();
            const bool wipeActive = ImGui::IsItemActive();
            if (wipeActive && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                const float mouseX = ImGui::GetIO().MousePos.x;
                splitRatio_ = clamp((mouseX - pos.x) / fitted.x, 0.0f, 1.0f);
            }
            wipeHandleHoverAnim_ = expLerp(wipeHandleHoverAnim_, (wipeHover || wipeActive) ? 1.0f : 0.0f, 14.0f, dt);

            const ImVec2 handleCenter(splitX, pos.y + fitted.y * 0.5f);
            const float handleR = 14.0f + wipeHandleHoverAnim_ * 3.0f;
            dl->AddCircleFilled(ImVec2(handleCenter.x, handleCenter.y + 2.0f), handleR, IM_COL32(0, 0, 0, 48));
            dl->AddCircleFilled(handleCenter, handleR, IM_COL32(255, 252, 248, 250));
            dl->AddCircle(handleCenter, handleR, kColSecondary, 0, 2.0f);
            const ImVec2 arrowSz = ImGui::CalcTextSize("<>");
            dl->AddText(
                ImVec2(handleCenter.x - arrowSz.x * 0.5f, handleCenter.y - arrowSz.y * 0.5f),
                kColSecondary,
                "<>");
        } else if (compareMode_ == CompareMode::SideBySide && canvasObserver_.originalSRV() != nullptr) {
            const float halfW = (areaSize.x - 42.0f) * 0.5f;
            const ImVec2 fitted = fitAspect(imgW, imgH, halfW, areaSize.y - 52.0f);
            const float topY = areaPos.y + (areaSize.y - fitted.y) * 0.5f + 6.0f;
            const float leftX = areaPos.x + 14.0f + (halfW - fitted.x) * 0.5f;
            const float rightX = areaPos.x + 28.0f + halfW + (halfW - fitted.x) * 0.5f;

            drawSoftShadow(dl, ImVec2(leftX, topY), ImVec2(leftX + fitted.x, topY + fitted.y), 8.0f, 4);
            dl->AddText(ImVec2(leftX, topY - 22.0f), kColMuted, "Original");
            dl->AddImageRounded(origTex, ImVec2(leftX, topY), ImVec2(leftX + fitted.x, topY + fitted.y), ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 8.0f);
            dl->AddRect(ImVec2(leftX, topY), ImVec2(leftX + fitted.x, topY + fitted.y), kColOutlineSoft, 8.0f);

            drawSoftShadow(dl, ImVec2(rightX, topY), ImVec2(rightX + fitted.x, topY + fitted.y), 8.0f, 4);
            dl->AddText(ImVec2(rightX, topY - 22.0f), kColSecondary, "Processed");
            dl->AddImageRounded(procTex, ImVec2(rightX, topY), ImVec2(rightX + fitted.x, topY + fitted.y), ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 8.0f);
            dl->AddRect(ImVec2(rightX, topY), ImVec2(rightX + fitted.x, topY + fitted.y), kColSecondary, 8.0f);
        }
    }
    ImGui::EndChild();

    // Fixed Split Wipe slider (0%..100% continuous!)
    if (compareMode_ == CompareMode::SplitWipe) {
        float splitPct = splitRatio_ * 100.0f;
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColMuted), "Split Wipe");
        ImGui::SameLine();
        const float sliderW = max(100.0f, ImGui::GetContentRegionAvail().x - 52.0f);
        if (drawTealSlider("##SplitWipeSlider", &splitPct, 0.0f, 100.0f, sliderW)) {
            splitRatio_ = clamp(splitPct / 100.0f, 0.0f, 1.0f);
        }
        ImGui::SameLine();
        ImGui::Text("%.0f%%", splitRatio_ * 100.0f);
    }

    ImGui::Separator();

    // Bottom Status Bar with color-coded pills
    ImDrawList* fdl = ImGui::GetWindowDrawList();
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColMuted), "%dx%d px", imgW, imgH);
    ImGui::SameLine(0.0f, 10.0f);

    char msBuf[32]{};
    snprintf(msBuf, sizeof(msBuf), "%.1f ms", document_.lastRenderTimeMs());
    const ImVec2 msPos = ImGui::GetCursorScreenPos();
    const bool fastRender = document_.lastRenderTimeMs() < 15.0;
    drawPillBadge(
        fdl,
        ImVec2(msPos.x, msPos.y + 2.0f),
        msBuf,
        fastRender ? kColAccentEmerSoft : kColAccentAmberSoft,
        withAlpha(fastRender ? kColAccentEmerald : kColAccentAmber, 0.45f),
        fastRender ? kColAccentEmerald : kColAccentAmber);
    ImGui::Dummy(ImVec2(ImGui::CalcTextSize(msBuf).x + 18.0f, 22.0f));

    ImGui::SameLine(0.0f, 8.0f);
    const string enhName = document_.enhancementStrategy().getName();
    const ImVec2 enhPos = ImGui::GetCursorScreenPos();
    drawPillBadge(
        fdl,
        ImVec2(enhPos.x, enhPos.y + 2.0f),
        enhName.c_str(),
        kColTertiarySoft,
        withAlpha(kColTertiary, 0.40f),
        kColTertiary);
    ImGui::Dummy(ImVec2(ImGui::CalcTextSize(enhName.c_str()).x + 18.0f, 22.0f));

    ImGui::SameLine(0.0f, 10.0f);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColMuted), "%s", document_.pipelineDescription().c_str());

    ImGui::EndChild();
}

void StudioApp::renderRightSidebar(float width, float height) {
    ImGui::BeginChild("RightSidebar", ImVec2(width, height), false);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(kColSurfaceBright));

    ImGui::BeginChild("EnhancementCard", ImVec2(0.0f, 148.0f), true, ImGuiWindowFlags_NoScrollbar);
    renderEnhancementSection();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::BeginChild("ExportCard", ImVec2(0.0f, 152.0f), true, ImGuiWindowFlags_NoScrollbar);
    renderExportSection();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::BeginChild("HistogramCard", ImVec2(0.0f, 186.0f), true, ImGuiWindowFlags_NoScrollbar);
    renderHistogramSection();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::BeginChild("LogCard", ImVec2(0.0f, 0.0f), true);
    renderActivityLogSection();
    ImGui::EndChild();

    ImGui::PopStyleColor();
    ImGui::EndChild();
}

void StudioApp::renderEnhancementSection() {
    ImGui::TextUnformatted("Enhancement Algorithm");
    drawRightAlignedPillBadge("STRATEGY", kColAccentCyanSoft, withAlpha(kColAccentCyan, 0.35f), kColAccentCyan);
    ImGui::Separator();

    struct Option {
        EnhancementType type;
        const char* label;
    };
    const Option options[4] = {
        {EnhancementType::None, "None"},
        {EnhancementType::AutoLevels, "Auto-Levels"},
        {EnhancementType::Sharpen, "Sharpen (3x3)"},
        {EnhancementType::SobelEdge, "Sobel Edges"}
    };

    const float cellW = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
    for (int i = 0; i < 4; ++i) {
        if (i % 2 == 1) {
            ImGui::SameLine(0.0f, 8.0f);
        }
        const bool active = (activeEnhancement_ == options[i].type);
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(active ? kColTertiarySoft : kColSurfaceCont));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(active ? kColTertiarySoft : kColSurfaceHover));
        ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(active ? kColTertiary : kColOutlineSoft));
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(active ? kColTertiary : kColInk));
        if (ImGui::Button(options[i].label, ImVec2(cellW, 28.0f))) {
            activeEnhancement_ = options[i].type;
            document_.setEnhancementStrategy(StrategyFactory::createEnhancer(activeEnhancement_));
        }
        ImGui::PopStyleColor(4);
    }

    ImGui::Spacing();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColMuted), "%s", document_.enhancementStrategy().getDescription().c_str());
}

void StudioApp::renderExportSection() {
    ImGui::TextUnformatted("Export Engine");
    drawRightAlignedPillBadge("STRATEGY+FACTORY", kColAccentCyanSoft, withAlpha(kColAccentCyan, 0.35f), kColAccentCyan);
    ImGui::Separator();

    const char* formatNames[4] = {"PNG (Lossless)", "BMP (24-bit)", "PPM (Binary P6)", "ASCII Art (.txt)"};
    int fmtIdx = static_cast<int>(activeExportFormat_);
    const float comboW = ImGui::GetContentRegionAvail().x * 0.56f;
    ImGui::SetNextItemWidth(comboW);
    if (ImGui::Combo("##ExportFormat", &fmtIdx, formatNames, 4)) {
        activeExportFormat_ = static_cast<ExportFormat>(fmtIdx);
        document_.setExportStrategy(StrategyFactory::createExporter(activeExportFormat_));
    }

    const auto& exporter = document_.exportStrategy();
    const string estSize = formatBytes(exporter.estimateFileSize(document_.processedImage()));
    ImGui::SameLine(0.0f, 8.0f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Est: %s", estSize.c_str());

    ImGui::TextWrapped("%s", exporter.getDescription().c_str());
    ImGui::Spacing();

    const float avail = ImGui::GetContentRegionAvail().x;
    const float asciiBtnW = 104.0f;
    const float exportBtnW = avail - asciiBtnW - 8.0f;

    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(kColPrimary));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(kColPrimaryHover));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::ColorConvertU32ToFloat4(kColPrimary));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 250, 244, 255));
    if (ImGui::Button("Export Image...", ImVec2(exportBtnW, 30.0f))) {
        string savePath;
        if (FileDialog::saveFile(hwnd_, exporter.getFileExtension(), exporter.getFormatName(), savePath)) {
            string err;
            if (document_.exportCurrentImage(savePath, err)) {
                triggerToast("Exported successfully to " + savePath, false);
            } else {
                triggerToast(err, true);
            }
        }
    }
    ImGui::PopStyleColor(4);

    ImGui::SameLine(0.0f, 8.0f);
    if (ImGui::Button("Preview ASCII", ImVec2(asciiBtnW, 30.0f))) {
        asciiPreviewCache_ = AsciiArtExportStrategy::renderToString(document_.processedImage(), 88);
        showAsciiPreview_ = true;
    }
}

void StudioApp::renderHistogramSection() {
    ImGui::TextUnformatted("Live RGB Histogram");
    drawRightAlignedPillBadge("OBSERVER", kColSecondarySoft, withAlpha(kColSecondary, 0.35f), kColSecondary);
    ImGui::Separator();

    const ImVec2 graphPos = ImGui::GetCursorScreenPos();
    const float graphW = ImGui::GetContentRegionAvail().x;
    const float graphH = 82.0f;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    dl->AddRectFilled(graphPos, ImVec2(graphPos.x + graphW, graphPos.y + graphH), IM_COL32(255, 255, 255, 255), 6.0f);
    dl->AddRect(graphPos, ImVec2(graphPos.x + graphW, graphPos.y + graphH), kColOutlineSoft, 6.0f);

    // Subtle horizontal guide lines
    for (int g = 1; g <= 3; ++g) {
        const float gy = graphPos.y + (graphH * g) / 4.0f;
        dl->AddLine(ImVec2(graphPos.x + 2.0f, gy), ImVec2(graphPos.x + graphW - 2.0f, gy), IM_COL32(236, 228, 218, 180));
    }

    const auto drawChannel = [&](const array<float, 256>& bins, ImU32 fillCol, ImU32 lineCol) {
        const float stepX = (graphW - 4.0f) / 255.0f;
        for (int i = 0; i < 255; ++i) {
            const float x0 = graphPos.x + 2.0f + i * stepX;
            const float x1 = graphPos.x + 2.0f + (i + 1) * stepX;
            const float y0 = graphPos.y + graphH - 3.0f - bins[i] * (graphH - 8.0f);
            const float y1 = graphPos.y + graphH - 3.0f - bins[i + 1] * (graphH - 8.0f);
            dl->AddQuadFilled(
                ImVec2(x0, graphPos.y + graphH - 2.0f),
                ImVec2(x0, y0),
                ImVec2(x1, y1),
                ImVec2(x1, graphPos.y + graphH - 2.0f),
                fillCol);
            dl->AddLine(ImVec2(x0, y0), ImVec2(x1, y1), lineCol, 1.25f);
        }
    };

    drawChannel(smoothLuma_,  IM_COL32(126, 108, 97, 30),  IM_COL32(126, 108, 97, 150));
    drawChannel(smoothRed_,   IM_COL32(190, 18, 60, 42),   IM_COL32(190, 18, 60, 215));
    drawChannel(smoothGreen_, IM_COL32(4, 108, 78, 42),    IM_COL32(4, 108, 78, 215));
    drawChannel(smoothBlue_,  IM_COL32(12, 100, 125, 42),  IM_COL32(12, 100, 125, 215));

    ImGui::Dummy(ImVec2(graphW, graphH + 4.0f));

    ImGui::Text(
        "Mean RGB %.0f/%.0f/%.0f",
        histogramObserver_.meanRed(),
        histogramObserver_.meanGreen(),
        histogramObserver_.meanBlue());
    char lumaBuf[32]{};
    snprintf(lumaBuf, sizeof(lumaBuf), "Luma %.0f", histogramObserver_.meanLuma());
    ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(lumaBuf).x);
    ImGui::TextDisabled("%s", lumaBuf);

    // 3-segment tonal distribution bar (Violet Shadows | Amber Midtones | Teal Highlights)
    const ImVec2 barPos = ImGui::GetCursorScreenPos();
    const float barW = ImGui::GetContentRegionAvail().x;
    const float barH = 6.0f;
    const float sumPct = max(1.0f, smoothShadow_ + smoothMidtone_ + smoothHighlight_);
    const float wSh = barW * (smoothShadow_ / sumPct);
    const float wMid = barW * (smoothMidtone_ / sumPct);
    const float wHi = max(0.0f, barW - wSh - wMid);

    dl->AddRectFilled(barPos, ImVec2(barPos.x + wSh, barPos.y + barH), kColTertiary, 3.0f);
    dl->AddRectFilled(ImVec2(barPos.x + wSh, barPos.y), ImVec2(barPos.x + wSh + wMid, barPos.y + barH), kColAccentAmber, 0.0f);
    dl->AddRectFilled(ImVec2(barPos.x + wSh + wMid, barPos.y), ImVec2(barPos.x + wSh + wMid + wHi, barPos.y + barH), kColSecondary, 3.0f);
    ImGui::Dummy(ImVec2(barW, barH + 3.0f));

    ImGui::TextDisabled(
        "Shadows %.0f%%     Mid %.0f%%     High %.0f%%",
        smoothShadow_,
        smoothMidtone_,
        smoothHighlight_);
}

void StudioApp::renderActivityLogSection() {
    ImGui::TextUnformatted("Live Event Log");
    const float rightX = ImGui::GetWindowContentRegionMax().x;
    ImGui::SameLine(max(0.0f, rightX - 122.0f));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 obsPos = ImGui::GetCursorScreenPos();
    drawPillBadge(dl, ImVec2(obsPos.x, obsPos.y - 1.0f), "OBSERVER", kColSecondarySoft, withAlpha(kColSecondary, 0.35f), kColSecondary);
    ImGui::SameLine(max(0.0f, rightX - 46.0f));
    if (ImGui::SmallButton("Clear")) {
        logObserver_.clear();
    }
    ImGui::Separator();

    ImGui::BeginChild("LogScrollArea", ImVec2(0.0f, 0.0f), false);
    const auto& entries = logObserver_.entries();
    ImDrawList* ldl = ImGui::GetWindowDrawList();

    for (size_t rev = 0; rev < entries.size(); ++rev) {
        const auto& entry = entries[entries.size() - 1 - rev];
        const ImVec2 rowPos = ImGui::GetCursorScreenPos();
        const float rowW = ImGui::GetContentRegionAvail().x;
        const float rowH = 22.0f;

        if (rev == 0 && logFlash_ > 0.01f) {
            ldl->AddRectFilled(
                ImVec2(rowPos.x - 2.0f, rowPos.y - 1.0f),
                ImVec2(rowPos.x + rowW, rowPos.y + rowH),
                withAlpha(kColSecondary, logFlash_ * 0.14f),
                5.0f);
        }

        ImU32 badgeBg = kColSurfaceCont;
        ImU32 badgeFg = kColInk;
        switch (entry.type) {
            case DocumentEventType::FilterAdded:     badgeBg = kColAccentAmberSoft; badgeFg = kColAccentAmber;   break;
            case DocumentEventType::FilterUpdated:   badgeBg = kColAccentCyanSoft;  badgeFg = kColAccentCyan;    break;
            case DocumentEventType::FilterReordered: badgeBg = kColTertiarySoft;    badgeFg = kColTertiary;      break;
            case DocumentEventType::PresetApplied:   badgeBg = kColSecondarySoft;   badgeFg = kColSecondary;     break;
            case DocumentEventType::StrategyChanged: badgeBg = kColTertiarySoft;    badgeFg = kColTertiary;      break;
            case DocumentEventType::ExportCompleted: badgeBg = kColAccentEmerSoft;  badgeFg = kColAccentEmerald; break;
            default:                                 badgeBg = kColSurfaceCont;     badgeFg = kColMuted;         break;
        }

        const char* tag = documentEventTypeToString(entry.type);
        drawPillBadge(ldl, ImVec2(rowPos.x, rowPos.y), tag, badgeBg, withAlpha(badgeFg, 0.30f), badgeFg);
        const float tagW = ImGui::CalcTextSize(tag).x + 22.0f;

        char msBuf[24]{};
        snprintf(msBuf, sizeof(msBuf), "%.1f ms", entry.renderTimeMs);
        const float msW = ImGui::CalcTextSize(msBuf).x;

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + tagW);
        ImGui::TextUnformatted(entry.summary.c_str());
        ImGui::SameLine(max(tagW + 60.0f, rowW - msW - 4.0f));
        ImGui::TextDisabled("%s", msBuf);
    }
    ImGui::EndChild();
}

void StudioApp::renderPatternInspectorModal() {
    ImGui::OpenPopup("##PatternInspectorModal");
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(760.0f, 515.0f), ImGuiCond_Appearing);

    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::ColorConvertU32ToFloat4(kColSurface));
    if (ImGui::BeginPopupModal("##PatternInspectorModal", &showPatternInspector_, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) {
        // Header row
        if (headerFont_) {
            ImGui::PushFont(headerFont_);
        }
        ImGui::TextUnformatted("Pattern Inspector - Live Architecture");
        if (headerFont_) {
            ImGui::PopFont();
        }
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - 28.0f);
        if (ImGui::Button("X", ImVec2(26.0f, 26.0f))) {
            showPatternInspector_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::TextDisabled("Real-time object graph, pipeline chain, and observer dispatch telemetry for the active session.");
        ImGui::Separator();
        ImGui::Spacing();

        const float halfW = (ImGui::GetContentRegionAvail().x - 12.0f) * 0.5f;
        const float cardH = 180.0f;

        // Card 1: Decorator Chain
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(kColSurfaceBright));
        ImGui::BeginChild("InspDecorator", ImVec2(halfW, cardH), true);
        ImGui::TextUnformatted("Decorator Chain");
        drawRightAlignedPillBadge("DECORATOR", kColAccentCyanSoft, withAlpha(kColAccentCyan, 0.35f), kColAccentCyan);
        ImGui::TextDisabled("Wraps the base ImageBuffer in ordered non-destructive nodes.");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(255, 255, 255, 255));
        ImGui::BeginChild("ChainBox", ImVec2(0.0f, 72.0f), true);
        if (monoFont_) {
            ImGui::PushFont(monoFont_);
        }
        ImGui::TextWrapped("%s", document_.pipelineDescription().c_str());
        if (monoFont_) {
            ImGui::PopFont();
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::TextDisabled("Active Depth: %zu layers", document_.layers().size());
        char totalMs[32]{};
        snprintf(totalMs, sizeof(totalMs), "%.1f ms total", document_.lastRenderTimeMs());
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(totalMs).x);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColAccentEmerald), "%s", totalMs);
        ImGui::EndChild();

        ImGui::SameLine(0.0f, 12.0f);

        // Card 2: Filter & Codec Factory
        ImGui::BeginChild("InspFactory", ImVec2(halfW, cardH), true);
        ImGui::TextUnformatted("Filter & Codec Factory");
        drawRightAlignedPillBadge("FACTORY", kColAccentAmberSoft, withAlpha(kColAccentAmber, 0.35f), kColAccentAmber);
        ImGui::TextDisabled("Instantiates filter nodes and export encoders from registered keys.");
        ImGui::Spacing();

        const float statW = (ImGui::GetContentRegionAvail().x - 16.0f) / 3.0f;
        const struct { const char* num; const char* lbl; ImU32 col; } stats[3] = {
            {"5", "Color",   kColAccentAmber},
            {"3", "Spatial", kColAccentCyan},
            {"2", "Overlay", kColAccentViolet}
        };
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(255, 255, 255, 255));
        for (int s = 0; s < 3; ++s) {
            if (s > 0) {
                ImGui::SameLine(0.0f, 8.0f);
            }
            ImGui::BeginChild(stats[s].lbl, ImVec2(statW, 64.0f), true, ImGuiWindowFlags_NoScrollbar);
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(stats[s].col), "%s", stats[s].num);
            ImGui::TextDisabled("%s", stats[s].lbl);
            ImGui::EndChild();
        }
        ImGui::PopStyleColor();
        ImGui::Spacing();
        ImGui::TextDisabled("Catalog: %zu filters", FilterFactory::getCatalog().size());
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - 110.0f);
        ImGui::TextDisabled("Exporters: 4 codecs");
        ImGui::EndChild();

        ImGui::Spacing();

        // Card 3: Active Strategies
        ImGui::BeginChild("InspStrategy", ImVec2(halfW, cardH), true);
        ImGui::TextUnformatted("Active Strategies");
        drawRightAlignedPillBadge("STRATEGY", kColTertiarySoft, withAlpha(kColTertiary, 0.35f), kColTertiary);
        ImGui::TextDisabled("Swaps post-processing enhancement and serialization at runtime.");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(255, 255, 255, 255));
        ImGui::BeginChild("StratRow1", ImVec2(0.0f, 36.0f), true, ImGuiWindowFlags_NoScrollbar);
        ImGui::TextDisabled("EnhancementStrategy");
        const string enh = document_.enhancementStrategy().getName();
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(enh.c_str()).x);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColSecondary), "%s", enh.c_str());
        ImGui::EndChild();

        ImGui::BeginChild("StratRow2", ImVec2(0.0f, 36.0f), true, ImGuiWindowFlags_NoScrollbar);
        ImGui::TextDisabled("ExportStrategy");
        const string exp = document_.exportStrategy().getFormatName();
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(exp.c_str()).x);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColTertiary), "%s", exp.c_str());
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::EndChild();

        ImGui::SameLine(0.0f, 12.0f);

        // Card 4: Attached Observers
        ImGui::BeginChild("InspObserver", ImVec2(halfW, cardH), true);
        ImGui::Text("Attached Observers (%zu)", document_.observerCount());
        drawRightAlignedPillBadge("OBSERVER", kColAccentEmerSoft, withAlpha(kColAccentEmerald, 0.35f), kColAccentEmerald);
        ImGui::TextDisabled("Subscribed views notified automatically on every mutation.");
        ImGui::Spacing();

        const float pulse = 0.55f + 0.45f * sin(animTime_ * 4.0f);
        const struct { const char* name; size_t count; } obsRows[3] = {
            {"CanvasTextureObserver", canvasObserver_.uploadCount()},
            {"HistogramObserver",     histogramObserver_.updateCount()},
            {"ActivityLogObserver",   logObserver_.notificationCount()}
        };
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(255, 255, 255, 255));
        for (int o = 0; o < 3; ++o) {
            ImGui::BeginChild(obsRows[o].name, ImVec2(0.0f, 30.0f), true, ImGuiWindowFlags_NoScrollbar);
            const ImVec2 dp = ImGui::GetCursorScreenPos();
            ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(dp.x + 5.0f, dp.y + 8.0f), 3.3f, withAlpha(kColAccentEmerald, pulse));
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 14.0f);
            ImGui::TextUnformatted(obsRows[o].name);
            char cntBuf[32]{};
            snprintf(cntBuf, sizeof(cntBuf), "%zu updates", obsRows[o].count);
            ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(cntBuf).x);
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kColAccentEmerald), "%s", cntBuf);
            ImGui::EndChild();
        }
        ImGui::PopStyleColor();
        ImGui::EndChild();
        ImGui::PopStyleColor();  // Insp card bg

        // Footer
        ImGui::Spacing();
        const int totalSec = static_cast<int>(sessionSeconds_);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled(
            "Session uptime: %02d:%02d:%02d  |  Non-destructive buffer active",
            totalSec / 3600,
            (totalSec / 60) % 60,
            totalSec % 60);

        const float closeW = 136.0f;
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - closeW);
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(kColPrimary));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(kColPrimaryHover));
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 250, 244, 255));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 15.0f);
        if (ImGui::Button("Back to Studio", ImVec2(closeW, 30.0f))) {
            showPatternInspector_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);

        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();
}

void StudioApp::renderAsciiPreviewModal() {
    ImGui::OpenPopup("ASCII Art Export Preview");
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(760.0f, 540.0f), ImGuiCond_Appearing);
    if (ImGui::BeginPopupModal("ASCII Art Export Preview", &showAsciiPreview_, ImGuiWindowFlags_NoCollapse)) {
        if (ImGui::Button("Copy to Clipboard")) {
            ImGui::SetClipboardText(asciiPreviewCache_.c_str());
            triggerToast("ASCII art copied to clipboard.", false);
        }
        ImGui::SameLine();
        if (ImGui::Button("Close")) {
            showAsciiPreview_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::Separator();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(255, 255, 255, 255));
        ImGui::BeginChild("AsciiScroll", ImVec2(0.0f, 0.0f), true, ImGuiWindowFlags_HorizontalScrollbar);
        if (monoFont_) {
            ImGui::PushFont(monoFont_);
        }
        ImGui::TextUnformatted(asciiPreviewCache_.c_str());
        if (monoFont_) {
            ImGui::PopFont();
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::EndPopup();
    }
}

void StudioApp::renderToastOverlay() {
    const float alpha = clamp(toastTimer_ * 1.5f, 0.0f, 1.0f);
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const ImVec2 ts = ImGui::CalcTextSize(toastMessage_.c_str());
    const float toastW = min(520.0f, ts.x + 42.0f);
    const float toastH = 38.0f;
    const float slideY = (1.0f - alpha) * 12.0f;
    const ImVec2 minPos(
        vp->WorkPos.x + (vp->WorkSize.x - toastW) * 0.5f,
        vp->WorkPos.y + vp->WorkSize.y - toastH - 22.0f + slideY);
    const ImVec2 maxPos(minPos.x + toastW, minPos.y + toastH);

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    drawSoftShadow(dl, minPos, maxPos, 10.0f, 3);
    dl->AddRectFilled(minPos, maxPos, withAlpha(kColSurfaceBright, alpha), 10.0f);
    const ImU32 accent = toastIsError_ ? kColError : kColAccentEmerald;
    dl->AddRect(minPos, maxPos, withAlpha(accent, alpha * 0.55f), 10.0f, 0, 1.2f);
    dl->AddRectFilled(
        ImVec2(minPos.x + 4.0f, minPos.y + 7.0f),
        ImVec2(minPos.x + 8.0f, maxPos.y - 7.0f),
        withAlpha(accent, alpha),
        2.0f);
    dl->AddText(
        ImVec2(minPos.x + 18.0f, minPos.y + (toastH - ts.y) * 0.5f),
        withAlpha(kColInk, alpha),
        toastMessage_.c_str());
}

}  // namespace pixelforge
