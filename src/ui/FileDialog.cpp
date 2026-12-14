#include "FileDialog.h"

#include <windows.h>
#include <commdlg.h>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#include <algorithm>
#include <cctype>
#include <vector>

using namespace std;

namespace pixelforge {

bool FileDialog::openImageFile(void* ownerHwnd, string& outPath) {
    char fileBuf[MAX_PATH] = {};
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = static_cast<HWND>(ownerHwnd);
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = sizeof(fileBuf);
    ofn.lpstrFilter = "Image Files (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameA(&ofn)) {
        outPath = fileBuf;
        return true;
    }
    return false;
}

bool FileDialog::saveFile(
    void* ownerHwnd,
    const string& defaultExt,
    const string& formatLabel,
    string& outPath) {
    char fileBuf[MAX_PATH] = "pixelforge_export";
    if (!defaultExt.empty()) {
        string initial = "pixelforge_export." + defaultExt;
        copy_n(initial.c_str(), min<size_t>(initial.size() + 1, sizeof(fileBuf)), fileBuf);
    }

    // Build double-null-terminated Win32 filter string
    string filter;
    filter += formatLabel + " (*." + defaultExt + ")";
    filter.push_back('\0');
    filter += "*." + defaultExt;
    filter.push_back('\0');
    filter += "All Files (*.*)";
    filter.push_back('\0');
    filter += "*.*";
    filter.push_back('\0');
    filter.push_back('\0');

    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = static_cast<HWND>(ownerHwnd);
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = sizeof(fileBuf);
    ofn.lpstrFilter = filter.data();
    ofn.nFilterIndex = 1;
    ofn.lpstrDefExt = defaultExt.c_str();
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetSaveFileNameA(&ofn)) {
        outPath = fileBuf;
        return true;
    }
    return false;
}

}  // namespace pixelforge
