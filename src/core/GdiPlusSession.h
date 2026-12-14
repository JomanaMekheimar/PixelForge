#pragma once

namespace pixelforge {

/// @brief Ensures Windows GDI+ is initialized once for the process and cleanly shut down.
class GdiPlusSession {
public:
    static bool ensureInitialized();

private:
    GdiPlusSession();
    ~GdiPlusSession();
    GdiPlusSession(const GdiPlusSession&) = delete;
    GdiPlusSession& operator=(const GdiPlusSession&) = delete;

    unsigned long long token_ = 0;
    bool initialized_ = false;
};

}  // namespace pixelforge
