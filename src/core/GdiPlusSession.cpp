#include "GdiPlusSession.h"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

namespace pixelforge {

GdiPlusSession::GdiPlusSession() {
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok) {
        token_ = static_cast<unsigned long long>(token);
        initialized_ = true;
    }
}

GdiPlusSession::~GdiPlusSession() {
    if (initialized_) {
        Gdiplus::GdiplusShutdown(static_cast<ULONG_PTR>(token_));
    }
}

bool GdiPlusSession::ensureInitialized() {
    static GdiPlusSession instance;
    return instance.initialized_;
}

}  // namespace pixelforge
