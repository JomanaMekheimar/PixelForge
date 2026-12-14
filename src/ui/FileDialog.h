#pragma once

#include <string>

using namespace std;

namespace pixelforge {

/// @brief Thin Win32 Open/Save file dialog helpers isolated from core domain logic.
class FileDialog {
public:
    static bool openImageFile(void* ownerHwnd, string& outPath);
    static bool saveFile(
        void* ownerHwnd,
        const string& defaultExt,
        const string& formatLabel,
        string& outPath);
};

}  // namespace pixelforge
