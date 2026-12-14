#include "ImageLoader.h"
#include "GdiPlusSession.h"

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
#include <cmath>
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
        len = MultiByteToWideChar(CP_ACP, 0, utf8.c_str(), -1, nullptr, 0);
        if (len <= 0) {
            return {};
        }
        wstring result(static_cast<size_t>(len), L'\0');
        MultiByteToWideChar(CP_ACP, 0, utf8.c_str(), -1, &result[0], len);
        result.pop_back();
        return result;
    }
    wstring result(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &result[0], len);
    result.pop_back();
    return result;
}

Pixel lerpPixel(Pixel a, Pixel b, float t) {
    const float u = clamp(t, 0.0f, 1.0f);
    return Pixel{
        clampByte(a.r + (b.r - a.r) * u),
        clampByte(a.g + (b.g - a.g) * u),
        clampByte(a.b + (b.b - a.b) * u),
        255
    };
}

Pixel blendAlpha(Pixel dst, Pixel src, float alpha) {
    const float a = clamp(alpha, 0.0f, 1.0f);
    return Pixel{
        clampByte(dst.r * (1.0f - a) + src.r * a),
        clampByte(dst.g * (1.0f - a) + src.g * a),
        clampByte(dst.b * (1.0f - a) + src.b * a),
        255
    };
}

float hash2D(int x, int y) {
    unsigned int n = static_cast<unsigned int>(x * 374761393 + y * 668265263);
    n = (n ^ (n >> 13U)) * 1274126177U;
    return static_cast<float>((n ^ (n >> 16U)) & 0xFFFFU) / 65535.0f;
}

}  // namespace

bool ImageLoader::loadFromFile(const string& path, ImageBuffer& outImage, string& outError) {
    if (!GdiPlusSession::ensureInitialized()) {
        outError = "Failed to initialize Windows GDI+ subsystem.";
        return false;
    }

    const wstring widePath = utf8ToWide(path);
    if (widePath.empty()) {
        outError = "Invalid or empty file path.";
        return false;
    }

    Gdiplus::Bitmap srcBitmap(widePath.c_str());
    if (srcBitmap.GetLastStatus() != Gdiplus::Ok) {
        outError = "Could not open image file: " + path;
        return false;
    }

    const int origW = static_cast<int>(srcBitmap.GetWidth());
    const int origH = static_cast<int>(srcBitmap.GetHeight());
    if (origW <= 0 || origH <= 0) {
        outError = "Image has invalid dimensions.";
        return false;
    }

    constexpr int kMaxW = 1920;
    constexpr int kMaxH = 1080;
    int targetW = origW;
    int targetH = origH;
    if (origW > kMaxW || origH > kMaxH) {
        const double scaleW = static_cast<double>(kMaxW) / origW;
        const double scaleH = static_cast<double>(kMaxH) / origH;
        const double scale = min(scaleW, scaleH);
        targetW = max(1, static_cast<int>(origW * scale));
        targetH = max(1, static_cast<int>(origH * scale));
    }

    Gdiplus::Bitmap argbBitmap(targetW, targetH, PixelFormat32bppARGB);
    if (argbBitmap.GetLastStatus() != Gdiplus::Ok) {
        outError = "Failed to allocate destination bitmap.";
        return false;
    }

    {
        Gdiplus::Graphics graphics(&argbBitmap);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.DrawImage(&srcBitmap, 0, 0, targetW, targetH);
    }

    Gdiplus::BitmapData data{};
    Gdiplus::Rect rect(0, 0, targetW, targetH);
    if (argbBitmap.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        outError = "Failed to lock bitmap pixels.";
        return false;
    }

    ImageBuffer result(targetW, targetH);
    const uint8_t* srcBytes = static_cast<const uint8_t*>(data.Scan0);
    for (int y = 0; y < targetH; ++y) {
        const uint8_t* row = srcBytes + static_cast<size_t>(y) * static_cast<size_t>(data.Stride);
        for (int x = 0; x < targetW; ++x) {
            const uint8_t b = row[x * 4 + 0];
            const uint8_t g = row[x * 4 + 1];
            const uint8_t r = row[x * 4 + 2];
            const uint8_t a = row[x * 4 + 3];
            result.at(x, y) = Pixel{r, g, b, a};
        }
    }

    argbBitmap.UnlockBits(&data);
    outImage = move(result);
    return true;
}

vector<string> ImageLoader::getSampleNames() {
    return {"Sunset Landscape", "Studio Color Chart", "Neon City Grid"};
}

ImageBuffer ImageLoader::generateSample(const string& sampleName) {
    if (sampleName == "Studio Color Chart") {
        return generateStudioColorChart();
    }
    if (sampleName == "Neon City Grid") {
        return generateNeonCityGrid();
    }
    return generateSunsetLandscape();
}

ImageBuffer ImageLoader::generateSunsetLandscape(int width, int height) {
    ImageBuffer img(width, height);
    const float horizonY = height * 0.62f;
    const float sunX = width * 0.64f;
    const float sunY = height * 0.42f;
    const float sunRadius = height * 0.13f;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const float fx = static_cast<float>(x) / static_cast<float>(width);
            const float fy = static_cast<float>(y) / static_cast<float>(height);

            if (y < horizonY) {
                const float skyT = static_cast<float>(y) / horizonY;
                Pixel skyTop{22, 26, 68, 255};
                Pixel skyMid{142, 58, 108, 255};
                Pixel skyLow{247, 138, 66, 255};
                Pixel col = (skyT < 0.55f)
                                ? lerpPixel(skyTop, skyMid, skyT / 0.55f)
                                : lerpPixel(skyMid, skyLow, (skyT - 0.55f) / 0.45f);

                // Subtle stars in the upper sky
                if (skyT < 0.48f && hash2D(x, y) > 0.9965f) {
                    const float twinkle = (1.0f - skyT / 0.48f) * 0.85f;
                    col = blendAlpha(col, Pixel{255, 250, 235, 255}, twinkle);
                }

                // Sun glow and disc
                const float dx = static_cast<float>(x) - sunX;
                const float dy = static_cast<float>(y) - sunY;
                const float dist = sqrt(dx * dx + dy * dy);
                if (dist < sunRadius * 2.8f) {
                    const float glow = pow(1.0f - dist / (sunRadius * 2.8f), 2.2f);
                    col = blendAlpha(col, Pixel{255, 200, 105, 255}, glow * 0.55f);
                }
                if (dist < sunRadius) {
                    const float coreT = dist / sunRadius;
                    const Pixel sunCol = lerpPixel(Pixel{255, 248, 200, 255}, Pixel{255, 165, 65, 255}, coreT);
                    col = blendAlpha(col, sunCol, 0.96f);
                }

                // Soft evening clouds
                const float cloudWave = sin(fx * 11.0f + 0.5f) * 0.03f + cos(fx * 23.0f) * 0.015f;
                if (fy > 0.20f + cloudWave && fy < 0.28f + cloudWave) {
                    const float cAlpha = 0.25f * sin((fy - (0.20f + cloudWave)) / 0.08f * 3.14159f);
                    col = blendAlpha(col, Pixel{255, 178, 152, 255}, cAlpha);
                }

                // Distant mountain range
                const float m1 = horizonY - height * (0.14f + 0.08f * sin(fx * 6.5f) + 0.04f * cos(fx * 15.0f));
                const float m2 = horizonY - height * (0.07f + 0.05f * cos(fx * 9.0f + 1.1f) + 0.025f * sin(fx * 21.0f));
                if (y > m1) {
                    col = lerpPixel(Pixel{64, 34, 72, 255}, Pixel{88, 44, 78, 255}, (y - m1) / (height * 0.16f));
                }
                if (y > m2) {
                    col = lerpPixel(Pixel{34, 21, 48, 255}, Pixel{48, 28, 62, 255}, (y - m2) / (height * 0.10f));
                }

                img.at(x, y) = col;
            } else {
                // Lake reflection with shimmer
                const float waterT = (static_cast<float>(y) - horizonY) / (height - horizonY);
                Pixel col = lerpPixel(Pixel{150, 74, 88, 255}, Pixel{20, 24, 52, 255}, waterT);
                const float waveOffset = sin(waterT * 55.0f + fx * 12.0f) * (6.0f + waterT * 26.0f);
                const float dxSun = abs(static_cast<float>(x) + waveOffset - sunX);
                const float reflWidth = sunRadius * (0.45f + waterT * 0.85f);
                if (dxSun < reflWidth) {
                    const float shimmer = (1.0f - dxSun / reflWidth) * (1.0f - waterT * 0.65f);
                    const float ripple = 0.55f + 0.45f * sin(static_cast<float>(y) * 0.7f);
                    col = blendAlpha(col, Pixel{255, 205, 115, 255}, shimmer * ripple * 0.8f);
                }
                img.at(x, y) = col;
            }
        }
    }
    return img;
}

ImageBuffer ImageLoader::generateStudioColorChart(int width, int height) {
    ImageBuffer img(width, height, Pixel{28, 30, 36, 255});
    if (width < 16 || height < 16) {
        return img;
    }

    static const Pixel palette[12] = {
        {214, 65, 58, 255},   {235, 134, 48, 255},  {240, 204, 58, 255},  {92, 184, 92, 255},
        {45, 180, 175, 255},  {58, 134, 232, 255},  {136, 84, 208, 255},  {224, 92, 162, 255},
        {178, 122, 74, 255},  {72, 112, 72, 255},   {68, 88, 132, 255},   {235, 235, 240, 255}
    };

    const int marginX = max(4, width / 16);
    const int marginY = max(4, height / 13);
    const int cols = 6;
    const int rows = 2;
    const int gap = max(2, min(width, height) / 40);
    const int cellW = max(1, (width - marginX * 2 - gap * (cols - 1)) / cols);
    const int cellH = max(1, (height / 2 - marginY - gap) / rows);

    // Top color swatches
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const Pixel swatch = palette[r * cols + c];
            const int x0 = marginX + c * (cellW + gap);
            const int y0 = marginY + r * (cellH + gap);
            for (int y = y0; y < min(height, y0 + cellH); ++y) {
                for (int x = x0; x < min(width, x0 + cellW); ++x) {
                    img.at(x, y) = swatch;
                }
            }
        }
    }

    // Middle grayscale ramp
    const int rampY0 = height / 2 + max(2, height / 30);
    const int rampH = max(4, height / 9);
    const int rampW = max(2, width - marginX * 2);
    for (int y = rampY0; y < min(height, rampY0 + rampH); ++y) {
        for (int x = marginX; x < min(width, marginX + rampW); ++x) {
            const float t = static_cast<float>(x - marginX) / static_cast<float>(rampW - 1);
            const uint8_t v = clampByte(t * 255.0f);
            img.at(x, y) = Pixel{v, v, v, 255};
        }
    }

    // Bottom RGB gradient bar & crisp geometric target circles (great for Blur/Sharpen/Sobel)
    const int botY0 = rampY0 + rampH + max(4, height / 20);
    const int botH = max(0, height - botY0 - marginY);
    const int leftBarW = max(1, rampW / 2 - gap);
    for (int y = botY0; y < min(height, botY0 + botH); ++y) {
        for (int x = marginX; x < min(width, marginX + leftBarW); ++x) {
            const float u = static_cast<float>(x - marginX) / static_cast<float>(leftBarW);
            const float v = static_cast<float>(y - botY0) / static_cast<float>(max(1, botH));
            img.at(x, y) = Pixel{
                clampByte(u * 255.0f),
                clampByte((1.0f - v) * 220.0f),
                clampByte((1.0f - u) * 255.0f),
                255
            };
        }
    }

    const int cx = marginX + (rampW * 3) / 4;
    const int cy = botY0 + botH / 2;
    const int maxR = max(1, min(botH / 2 - 2, rampW / 4 - gap));
    const int ringStep = max(2, maxR / 6);
    for (int y = botY0; y < min(height, botY0 + botH); ++y) {
        for (int x = marginX + rampW / 2 + gap; x < min(width, marginX + rampW); ++x) {
            const float dx = static_cast<float>(x - cx);
            const float dy = static_cast<float>(y - cy);
            const float d = sqrt(dx * dx + dy * dy);
            if (d < maxR) {
                const int ring = static_cast<int>(d / static_cast<float>(ringStep));
                img.at(x, y) = (ring % 2 == 0) ? Pixel{240, 244, 248, 255} : Pixel{36, 42, 56, 255};
            }
        }
    }

    return img;
}

ImageBuffer ImageLoader::generateNeonCityGrid(int width, int height) {
    ImageBuffer img(width, height);
    const int horizonY = static_cast<int>(height * 0.56f);
    const float moonX = width * 0.5f;
    const float moonY = height * 0.31f;
    const float moonR = height * 0.16f;

    for (int y = 0; y < horizonY; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(horizonY);
        const Pixel bg = lerpPixel(Pixel{12, 10, 34, 255}, Pixel{78, 18, 86, 255}, t);
        for (int x = 0; x < width; ++x) {
            Pixel col = bg;
            if (hash2D(x, y) > 0.997f && t < 0.65f) {
                col = Pixel{210, 235, 255, 255};
            }
            const float dx = static_cast<float>(x) - moonX;
            const float dy = static_cast<float>(y) - moonY;
            const float dist = sqrt(dx * dx + dy * dy);
            if (dist < moonR) {
                const float mt = static_cast<float>(y - (moonY - moonR)) / (2.0f * moonR);
                const bool stripeGap = (mt > 0.45f) && ((y / 6) % 3 == 0);
                if (!stripeGap) {
                    col = lerpPixel(Pixel{255, 230, 110, 255}, Pixel{255, 58, 136, 255}, mt);
                }
            }
            img.at(x, y) = col;
        }
    }

    // Skyline silhouettes with lit windows
    struct Building { int x0, x1, topY; Pixel accent; };
    const vector<Building> buildings = {
        {0, 75, horizonY - 95, {0, 220, 255, 255}},
        {70, 140, horizonY - 145, {255, 70, 180, 255}},
        {135, 215, horizonY - 75, {0, 220, 255, 255}},
        {210, 290, horizonY - 175, {255, 190, 60, 255}},
        {285, 360, horizonY - 110, {255, 70, 180, 255}},
        {440, 520, horizonY - 130, {0, 220, 255, 255}},
        {515, 605, horizonY - 190, {255, 70, 180, 255}},
        {600, 680, horizonY - 90, {0, 220, 255, 255}},
        {675, 750, horizonY - 155, {255, 190, 60, 255}},
        {745, width, horizonY - 105, {255, 70, 180, 255}}
    };
    for (const auto& b : buildings) {
        for (int y = max(0, b.topY); y < horizonY; ++y) {
            for (int x = max(0, b.x0); x < min(width, b.x1); ++x) {
                Pixel c{16, 14, 32, 255};
                const bool isWinX = ((x - b.x0) % 14) >= 4 && ((x - b.x0) % 14) <= 9;
                const bool isWinY = ((y - b.topY) % 16) >= 5 && ((y - b.topY) % 16) <= 10;
                if (isWinX && isWinY && hash2D(x / 14, y / 16) > 0.35f) {
                    c = b.accent;
                }
                img.at(x, y) = c;
            }
        }
    }

    // Perspective synthwave grid
    const float centerX = width * 0.5f;
    for (int y = horizonY; y < height; ++y) {
        const float depth = static_cast<float>(y - horizonY + 1) / static_cast<float>(height - horizonY);
        const Pixel floorCol = lerpPixel(Pixel{26, 10, 48, 255}, Pixel{10, 8, 24, 255}, depth);
        for (int x = 0; x < width; ++x) {
            Pixel c = floorCol;
            const float worldX = (static_cast<float>(x) - centerX) / (0.12f + depth * 1.4f);
            const float worldZ = 1.0f / (0.04f + depth * 0.96f);
            const float gx = abs(worldX * 0.04f - round(worldX * 0.04f));
            const float gz = abs(worldZ * 0.38f - round(worldZ * 0.38f));
            if (gx < 0.045f || gz < 0.06f || y == horizonY || y == horizonY + 1) {
                c = blendAlpha(c, Pixel{0, 230, 255, 255}, 0.85f);
            }
            img.at(x, y) = c;
        }
    }

    return img;
}

}  // namespace pixelforge
