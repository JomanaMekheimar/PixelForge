#include "ExportStrategies.h"
#include "../../core/GdiPlusSession.h"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <vector>

using namespace std;

namespace pixelforge {

namespace {

wstring utf8ToWide(const string& utf8) {
    if (utf8.empty()) {
        return {};
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (len <= 0) {
        return {};
    }
    wstring result(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &result[0], len);
    result.pop_back();
    return result;
}

bool getEncoderClsid(const wchar_t* mimeType, CLSID* outClsid) {
    UINT num = 0;
    UINT size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) {
        return false;
    }

    vector<uint8_t> buffer(size);
    auto* encoders = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buffer.data());
    if (Gdiplus::GetImageEncoders(num, size, encoders) != Gdiplus::Ok) {
        return false;
    }

    for (UINT i = 0; i < num; ++i) {
        if (wcscmp(encoders[i].MimeType, mimeType) == 0) {
            *outClsid = encoders[i].Clsid;
            return true;
        }
    }
    return false;
}

void writeU16LE(ofstream& out, uint16_t v) {
    const uint8_t bytes[2] = {
        static_cast<uint8_t>(v & 0xFFU),
        static_cast<uint8_t>((v >> 8U) & 0xFFU)
    };
    out.write(reinterpret_cast<const char*>(bytes), 2);
}

void writeU32LE(ofstream& out, uint32_t v) {
    const uint8_t bytes[4] = {
        static_cast<uint8_t>(v & 0xFFU),
        static_cast<uint8_t>((v >> 8U) & 0xFFU),
        static_cast<uint8_t>((v >> 16U) & 0xFFU),
        static_cast<uint8_t>((v >> 24U) & 0xFFU)
    };
    out.write(reinterpret_cast<const char*>(bytes), 4);
}

void writeI32LE(ofstream& out, int32_t v) {
    writeU32LE(out, static_cast<uint32_t>(v));
}

}  // namespace

bool PngExportStrategy::exportImage(const ImageBuffer& image, const string& filePath, string& outError) const {
    if (image.empty()) {
        outError = "Cannot export an empty image.";
        return false;
    }
    if (!GdiPlusSession::ensureInitialized()) {
        outError = "Failed to initialize GDI+ for PNG export.";
        return false;
    }

    CLSID pngClsid{};
    if (!getEncoderClsid(L"image/png", &pngClsid)) {
        outError = "PNG encoder CLSID not found.";
        return false;
    }

    const int w = image.width();
    const int h = image.height();
    Gdiplus::Bitmap bitmap(w, h, PixelFormat32bppARGB);
    Gdiplus::BitmapData data{};
    Gdiplus::Rect rect(0, 0, w, h);
    if (bitmap.LockBits(&rect, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        outError = "Failed to lock PNG bitmap buffer.";
        return false;
    }

    uint8_t* dstBytes = static_cast<uint8_t*>(data.Scan0);
    for (int y = 0; y < h; ++y) {
        uint8_t* row = dstBytes + static_cast<size_t>(y) * static_cast<size_t>(data.Stride);
        for (int x = 0; x < w; ++x) {
            const Pixel& p = image.at(x, y);
            row[x * 4 + 0] = p.b;
            row[x * 4 + 1] = p.g;
            row[x * 4 + 2] = p.r;
            row[x * 4 + 3] = p.a;
        }
    }
    bitmap.UnlockBits(&data);

    const wstring widePath = utf8ToWide(filePath);
    if (bitmap.Save(widePath.c_str(), &pngClsid, nullptr) != Gdiplus::Ok) {
        outError = "Failed to save PNG file to: " + filePath;
        return false;
    }
    return true;
}

size_t PngExportStrategy::estimateFileSize(const ImageBuffer& image) const {
    if (image.empty()) {
        return 0;
    }
    // Typical PNG lossless compression ratio (~45% of raw RGB)
    return static_cast<size_t>(image.pixelCount() * 3 * 0.45);
}

bool BmpExportStrategy::exportImage(const ImageBuffer& image, const string& filePath, string& outError) const {
    if (image.empty()) {
        outError = "Cannot export an empty image.";
        return false;
    }

    ofstream out(filePath, ios::binary);
    if (!out) {
        outError = "Failed to open BMP file for writing: " + filePath;
        return false;
    }

    const int w = image.width();
    const int h = image.height();
    const int rowBytes = w * 3;
    const int padding = (4 - (rowBytes % 4)) % 4;
    const uint32_t stride = static_cast<uint32_t>(rowBytes + padding);
    const uint32_t pixelDataSize = stride * static_cast<uint32_t>(h);
    const uint32_t fileSize = 14U + 40U + pixelDataSize;

    // BITMAPFILEHEADER (14 bytes)
    out.put('B');
    out.put('M');
    writeU32LE(out, fileSize);
    writeU16LE(out, 0);
    writeU16LE(out, 0);
    writeU32LE(out, 54U);

    // BITMAPINFOHEADER (40 bytes)
    writeU32LE(out, 40U);
    writeI32LE(out, w);
    writeI32LE(out, h);  // positive = bottom-up rows
    writeU16LE(out, 1);
    writeU16LE(out, 24);
    writeU32LE(out, 0);
    writeU32LE(out, pixelDataSize);
    writeI32LE(out, 2835);
    writeI32LE(out, 2835);
    writeU32LE(out, 0);
    writeU32LE(out, 0);

    vector<uint8_t> rowBuf(stride, 0);
    for (int y = h - 1; y >= 0; --y) {
        for (int x = 0; x < w; ++x) {
            const Pixel& p = image.at(x, y);
            rowBuf[static_cast<size_t>(x) * 3 + 0] = p.b;
            rowBuf[static_cast<size_t>(x) * 3 + 1] = p.g;
            rowBuf[static_cast<size_t>(x) * 3 + 2] = p.r;
        }
        out.write(reinterpret_cast<const char*>(rowBuf.data()), static_cast<streamsize>(stride));
    }

    if (!out.good()) {
        outError = "I/O error while writing BMP file.";
        return false;
    }
    return true;
}

size_t BmpExportStrategy::estimateFileSize(const ImageBuffer& image) const {
    if (image.empty()) {
        return 0;
    }
    const size_t rowBytes = static_cast<size_t>(image.width()) * 3;
    const size_t padding = (4 - (rowBytes % 4)) % 4;
    return 54 + (rowBytes + padding) * static_cast<size_t>(image.height());
}

bool PpmExportStrategy::exportImage(const ImageBuffer& image, const string& filePath, string& outError) const {
    if (image.empty()) {
        outError = "Cannot export an empty image.";
        return false;
    }

    ofstream out(filePath, ios::binary);
    if (!out) {
        outError = "Failed to open PPM file for writing: " + filePath;
        return false;
    }

    out << "P6\n" << image.width() << " " << image.height() << "\n255\n";
    vector<uint8_t> rgbBuffer(image.pixelCount() * 3);
    size_t idx = 0;
    for (const Pixel& p : image.pixels()) {
        rgbBuffer[idx++] = p.r;
        rgbBuffer[idx++] = p.g;
        rgbBuffer[idx++] = p.b;
    }
    out.write(reinterpret_cast<const char*>(rgbBuffer.data()), static_cast<streamsize>(rgbBuffer.size()));
    if (!out.good()) {
        outError = "I/O error while writing PPM file.";
        return false;
    }
    return true;
}

size_t PpmExportStrategy::estimateFileSize(const ImageBuffer& image) const {
    if (image.empty()) {
        return 0;
    }
    return 18 + image.pixelCount() * 3;
}

string AsciiArtExportStrategy::renderToString(const ImageBuffer& image, int columns) {
    if (image.empty() || columns <= 0) {
        return "";
    }

    static constexpr const char* kRamp = " .:-=+*#%@";
    static constexpr int kRampLen = 10;

    const int w = image.width();
    const int h = image.height();
    const int outCols = min(columns, w);
    // Terminal characters are roughly twice as tall as they are wide
    const int outRows = max(1, static_cast<int>(static_cast<double>(h) * outCols / (2.0 * w)));

    ostringstream oss;
    for (int ry = 0; ry < outRows; ++ry) {
        const int y0 = (ry * h) / outRows;
        const int y1 = max(y0 + 1, ((ry + 1) * h) / outRows);
        for (int rx = 0; rx < outCols; ++rx) {
            const int x0 = (rx * w) / outCols;
            const int x1 = max(x0 + 1, ((rx + 1) * w) / outCols);
            double sumLuma = 0.0;
            int count = 0;
            for (int y = y0; y < y1; ++y) {
                for (int x = x0; x < x1; ++x) {
                    const Pixel& p = image.at(x, y);
                    sumLuma += 0.299 * p.r + 0.587 * p.g + 0.114 * p.b;
                    ++count;
                }
            }
            const double avg = sumLuma / max(1, count);
            const int rampIdx = clamp(static_cast<int>((avg / 255.0) * (kRampLen - 1) + 0.5), 0, kRampLen - 1);
            oss << kRamp[rampIdx];
        }
        oss << '\n';
    }
    return oss.str();
}

bool AsciiArtExportStrategy::exportImage(const ImageBuffer& image, const string& filePath, string& outError) const {
    if (image.empty()) {
        outError = "Cannot export an empty image.";
        return false;
    }

    ofstream out(filePath, ios::binary);
    if (!out) {
        outError = "Failed to open ASCII art file for writing: " + filePath;
        return false;
    }

    const string art = renderToString(image, 96);
    out.write(art.data(), static_cast<streamsize>(art.size()));
    if (!out.good()) {
        outError = "I/O error while writing ASCII art file.";
        return false;
    }
    return true;
}

size_t AsciiArtExportStrategy::estimateFileSize(const ImageBuffer& image) const {
    if (image.empty()) {
        return 0;
    }
    const int cols = min(96, image.width());
    const int rows = max(1, static_cast<int>(static_cast<double>(image.height()) * cols / (2.0 * image.width())));
    return static_cast<size_t>((cols + 1) * rows);
}

}  // namespace pixelforge
