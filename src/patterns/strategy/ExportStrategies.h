#pragma once

#include "IExportStrategy.h"

using namespace std;

namespace pixelforge {

class PngExportStrategy final : public IExportStrategy {
public:
    bool exportImage(const ImageBuffer& image, const string& filePath, string& outError) const override;
    string getFormatName() const override { return "PNG (Lossless)"; }
    string getFileExtension() const override { return "png"; }
    string getDescription() const override {
        return "Compressed lossless RGBA image encoded via Windows GDI+.";
    }
    size_t estimateFileSize(const ImageBuffer& image) const override;
    ExportFormat getFormat() const override { return ExportFormat::PNG; }
};

class BmpExportStrategy final : public IExportStrategy {
public:
    bool exportImage(const ImageBuffer& image, const string& filePath, string& outError) const override;
    string getFormatName() const override { return "BMP (24-bit Bitmap)"; }
    string getFileExtension() const override { return "bmp"; }
    string getDescription() const override {
        return "Uncompressed 24-bit BGR Windows Bitmap written directly in C++.";
    }
    size_t estimateFileSize(const ImageBuffer& image) const override;
    ExportFormat getFormat() const override { return ExportFormat::BMP; }
};

class PpmExportStrategy final : public IExportStrategy {
public:
    bool exportImage(const ImageBuffer& image, const string& filePath, string& outError) const override;
    string getFormatName() const override { return "PPM (Binary P6)"; }
    string getFileExtension() const override { return "ppm"; }
    string getDescription() const override {
        return "Minimalist Portable Pixmap (P6) raw RGB raster format.";
    }
    size_t estimateFileSize(const ImageBuffer& image) const override;
    ExportFormat getFormat() const override { return ExportFormat::PPM; }
};

class AsciiArtExportStrategy final : public IExportStrategy {
public:
    bool exportImage(const ImageBuffer& image, const string& filePath, string& outError) const override;
    string getFormatName() const override { return "ASCII Art (.txt)"; }
    string getFileExtension() const override { return "txt"; }
    string getDescription() const override {
        return "Converts luminance into a 96-column character-art text portrait.";
    }
    size_t estimateFileSize(const ImageBuffer& image) const override;
    ExportFormat getFormat() const override { return ExportFormat::ASCII; }

    static string renderToString(const ImageBuffer& image, int columns = 96);
};

}  // namespace pixelforge
