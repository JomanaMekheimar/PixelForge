#pragma once

#include "../../core/ImageBuffer.h"

#include <cstddef>
#include <string>

using namespace std;

namespace pixelforge {

enum class ExportFormat {
    PNG,
    BMP,
    PPM,
    ASCII
};

/// @brief Strategy Pattern: Abstract serialization strategy for exporting rendered images.
class IExportStrategy {
public:
    virtual ~IExportStrategy() = default;

    virtual bool exportImage(const ImageBuffer& image, const string& filePath, string& outError) const = 0;
    virtual string getFormatName() const = 0;
    virtual string getFileExtension() const = 0;
    virtual string getDescription() const = 0;
    virtual size_t estimateFileSize(const ImageBuffer& image) const = 0;
    virtual ExportFormat getFormat() const = 0;
};

}  // namespace pixelforge
