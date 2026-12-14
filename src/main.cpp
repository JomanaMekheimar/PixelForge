#include "core/ImageLoader.h"
#include "patterns/observer/ImageDocument.h"
#include "ui/ActivityLogObserver.h"
#include "ui/CanvasTextureObserver.h"
#include "ui/HistogramObserver.h"
#include "ui/StudioApp.h"

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

#include <d3d11.h>
#include <dwmapi.h>
#include <tchar.h>
#include <windows.h>

#include <cstring>
#include <filesystem>
#include <string>

using namespace std;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {

ID3D11Device* g_pd3dDevice = nullptr;
ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
IDXGISwapChain* g_pSwapChain = nullptr;
ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
UINT g_ResizeWidth = 0;
UINT g_ResizeHeight = 0;

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    if (SUCCEEDED(g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer))) && pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel{};
    const D3D_FEATURE_LEVEL featureLevelArray[2] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_0
    };

    HRESULT res = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        createDeviceFlags,
        featureLevelArray,
        2,
        D3D11_SDK_VERSION,
        &sd,
        &g_pSwapChain,
        &g_pd3dDevice,
        &featureLevel,
        &g_pd3dDeviceContext);

    if (res == DXGI_ERROR_UNSUPPORTED || FAILED(res)) {
        // Automatic WARP software fallback for headless or virtualized systems
        res = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            createDeviceFlags,
            featureLevelArray,
            2,
            D3D11_SDK_VERSION,
            &sd,
            &g_pSwapChain,
            &g_pd3dDevice,
            &featureLevel,
            &g_pd3dDeviceContext);
    }

    if (FAILED(res)) {
        return false;
    }

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) {
        g_pSwapChain->Release();
        g_pSwapChain = nullptr;
    }
    if (g_pd3dDeviceContext) {
        g_pd3dDeviceContext->Release();
        g_pd3dDeviceContext = nullptr;
    }
    if (g_pd3dDevice) {
        g_pd3dDevice->Release();
        g_pd3dDevice = nullptr;
    }
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) {
        return TRUE;
    }

    switch (msg) {
        case WM_SIZE:
            if (wParam == SIZE_MINIMIZED) {
                return 0;
            }
            g_ResizeWidth = LOWORD(lParam);
            g_ResizeHeight = HIWORD(lParam);
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU) {
                return 0;
            }
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

}  // namespace

int main(int argc, char** argv) {
    bool smokeTest = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--smoke-test") == 0) {
            smokeTest = true;
        }
    }

    ImGui_ImplWin32_EnableDpiAwareness();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"PixelForgeStudioWndClass";
    RegisterClassExW(&wc);

    const int showFlag = smokeTest ? SW_HIDE : SW_SHOWDEFAULT;
    HWND hwnd = CreateWindowW(
        wc.lpszClassName,
        L"PixelForge Studio - C++ Design Patterns Photo Editor",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1420,
        860,
        nullptr,
        nullptr,
        wc.hInstance,
        nullptr);

    if (!hwnd) {
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Use light native title bar to harmonize with the warm ivory Stitch studio theme
    const BOOL useDarkTitleBar = FALSE;
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &useDarkTitleBar, sizeof(useDarkTitleBar));

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        DestroyWindow(hwnd);
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 2;
    }

    ShowWindow(hwnd, showFlag);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    pixelforge::StudioApp::applyStudioTheme();

    // Load crisp Segoe UI + Semibold + Consolas fonts if available on Windows
    ImFont* mainFont = nullptr;
    ImFont* headerFont = nullptr;
    ImFont* monoFont = nullptr;
    if (GetFileAttributesA("C:\\Windows\\Fonts\\segoeui.ttf") != INVALID_FILE_ATTRIBUTES) {
        mainFont = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 15.5f);
    }
    if (!mainFont) {
        mainFont = io.Fonts->AddFontDefault();
    }
    if (GetFileAttributesA("C:\\Windows\\Fonts\\seguisb.ttf") != INVALID_FILE_ATTRIBUTES) {
        headerFont = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\seguisb.ttf", 17.5f);
    }
    if (GetFileAttributesA("C:\\Windows\\Fonts\\consola.ttf") != INVALID_FILE_ATTRIBUTES) {
        monoFont = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consola.ttf", 12.5f);
    }

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    // Wire up Subject + 3 Observers + Studio UI
    pixelforge::ImageDocument document;
    pixelforge::CanvasTextureObserver canvasObserver(g_pd3dDevice, g_pd3dDeviceContext);
    pixelforge::HistogramObserver histogramObserver;
    pixelforge::ActivityLogObserver logObserver;

    document.attachObserver(&canvasObserver);
    document.attachObserver(&histogramObserver);
    document.attachObserver(&logObserver);

    document.setBaseImage(pixelforge::ImageLoader::generateSunsetLandscape(), "Sunset Landscape");
    document.applyPreset("Vintage Film");

    // Load PixelForge hexagonal aperture logo texture for splash screen & toolbar
    ID3D11Texture2D* logoTexture = nullptr;
    ID3D11ShaderResourceView* logoSRV = nullptr;
    {
        char exePathBuf[MAX_PATH] = {};
        GetModuleFileNameA(nullptr, exePathBuf, MAX_PATH);
        const filesystem::path exeDir = filesystem::path(exePathBuf).parent_path();
        const filesystem::path candidates[] = {
            exeDir / "assets" / "logo.png",
            exeDir.parent_path() / "assets" / "logo.png",
            filesystem::path("PixelForge/assets/logo.png"),
            filesystem::path("assets/logo.png")
        };
        pixelforge::ImageBuffer logoImg;
        string logoErr;
        for (const auto& candidate : candidates) {
            if (filesystem::exists(candidate) &&
                pixelforge::ImageLoader::loadFromFile(candidate.string(), logoImg, logoErr) &&
                !logoImg.empty()) {
                D3D11_TEXTURE2D_DESC desc{};
                desc.Width = static_cast<UINT>(logoImg.width());
                desc.Height = static_cast<UINT>(logoImg.height());
                desc.MipLevels = 1;
                desc.ArraySize = 1;
                desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                desc.SampleDesc.Count = 1;
                desc.Usage = D3D11_USAGE_DEFAULT;
                desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

                D3D11_SUBRESOURCE_DATA initData{};
                initData.pSysMem = logoImg.rawData();
                initData.SysMemPitch = static_cast<UINT>(logoImg.width() * 4);

                if (SUCCEEDED(g_pd3dDevice->CreateTexture2D(&desc, &initData, &logoTexture)) && logoTexture) {
                    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
                    srvDesc.Format = desc.Format;
                    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
                    srvDesc.Texture2D.MipLevels = 1;
                    g_pd3dDevice->CreateShaderResourceView(logoTexture, &srvDesc, &logoSRV);
                }
                break;
            }
        }
    }

    pixelforge::StudioApp studio(document, canvasObserver, histogramObserver, logObserver, hwnd);
    studio.setHeaderFont(headerFont);
    studio.setMonospaceFont(monoFont);
    studio.setLogoTexture(logoSRV);
    studio.setSkipSplash(smokeTest);

    const float clearColor[4] = {1.000f, 0.973f, 0.941f, 1.0f};
    bool done = false;
    int smokeFrames = 0;

    while (!done) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) {
                done = true;
            }
        }
        if (done) {
            break;
        }

        if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = 0;
            g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        studio.renderFrame();

        ImGui::Render();
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clearColor);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_pSwapChain->Present(smokeTest ? 0 : 1, 0);

        if (smokeTest) {
            ++smokeFrames;
            if (smokeFrames >= 3) {
                done = true;
            }
        }
    }

    const int exitCode = (smokeTest &&
        (canvasObserver.uploadCount() == 0 ||
         histogramObserver.updateCount() == 0 ||
         logObserver.notificationCount() == 0))
            ? 3
            : 0;

    document.detachObserver(&logObserver);
    document.detachObserver(&histogramObserver);
    document.detachObserver(&canvasObserver);

    if (logoSRV) {
        logoSRV->Release();
        logoSRV = nullptr;
    }
    if (logoTexture) {
        logoTexture->Release();
        logoTexture = nullptr;
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return exitCode;
}
