#include "ConcreteFilters.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace std;

namespace pixelforge {

namespace {

inline float blendChannel(uint8_t orig, float target, float t) {
    return static_cast<float>(orig) * (1.0f - t) + target * t;
}

// 5x7 pixel glyphs for crisp "PIXELFORGE" watermark rendering
struct Glyph5x7 {
    char ch;
    uint8_t rows[7];
};

const Glyph5x7* findGlyph(char ch) {
    static constexpr Glyph5x7 kFont[] = {
        {'P', {0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000}},
        {'I', {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111}},
        {'X', {0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001}},
        {'E', {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111}},
        {'L', {0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111}},
        {'F', {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000}},
        {'O', {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110}},
        {'R', {0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001}},
        {'G', {0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01110}}
    };
    for (const auto& g : kFont) {
        if (g.ch == ch) {
            return &g;
        }
    }
    return nullptr;
}

void drawScaledPixel(ImageBuffer& img, int x0, int y0, int scale, Pixel color, float alpha) {
    const int w = img.width();
    const int h = img.height();
    for (int dy = 0; dy < scale; ++dy) {
        const int py = y0 + dy;
        if (py < 0 || py >= h) {
            continue;
        }
        for (int dx = 0; dx < scale; ++dx) {
            const int px = x0 + dx;
            if (px < 0 || px >= w) {
                continue;
            }
            Pixel& dst = img.at(px, py);
            dst.r = clampByte(dst.r * (1.0f - alpha) + color.r * alpha);
            dst.g = clampByte(dst.g * (1.0f - alpha) + color.g * alpha);
            dst.b = clampByte(dst.b * (1.0f - alpha) + color.b * alpha);
        }
    }
}

}  // namespace

void GrayscaleDecorator::applyEffect(ImageBuffer& image) const {
    const float t = clamp(param_, 0.0f, 100.0f) / 100.0f;
    if (t <= 0.0f) {
        return;
    }
    for (Pixel& p : image.pixels()) {
        const float luma = 0.299f * p.r + 0.587f * p.g + 0.114f * p.b;
        p.r = clampByte(blendChannel(p.r, luma, t));
        p.g = clampByte(blendChannel(p.g, luma, t));
        p.b = clampByte(blendChannel(p.b, luma, t));
    }
}

void SepiaDecorator::applyEffect(ImageBuffer& image) const {
    const float t = clamp(param_, 0.0f, 100.0f) / 100.0f;
    if (t <= 0.0f) {
        return;
    }
    for (Pixel& p : image.pixels()) {
        const float sr = 0.393f * p.r + 0.769f * p.g + 0.189f * p.b;
        const float sg = 0.349f * p.r + 0.686f * p.g + 0.168f * p.b;
        const float sb = 0.272f * p.r + 0.534f * p.g + 0.131f * p.b;
        p.r = clampByte(blendChannel(p.r, sr, t));
        p.g = clampByte(blendChannel(p.g, sg, t));
        p.b = clampByte(blendChannel(p.b, sb, t));
    }
}

void BrightnessDecorator::applyEffect(ImageBuffer& image) const {
    const float delta = clamp(param_, -100.0f, 100.0f) * 2.55f;
    for (Pixel& p : image.pixels()) {
        p.r = clampByte(static_cast<float>(p.r) + delta);
        p.g = clampByte(static_cast<float>(p.g) + delta);
        p.b = clampByte(static_cast<float>(p.b) + delta);
    }
}

void ContrastDecorator::applyEffect(ImageBuffer& image) const {
    const float c = clamp(param_, -100.0f, 100.0f) * 2.55f;
    const float factor = (259.0f * (c + 255.0f)) / (255.0f * (259.0f - c));
    for (Pixel& p : image.pixels()) {
        p.r = clampByte(factor * (static_cast<float>(p.r) - 128.0f) + 128.0f);
        p.g = clampByte(factor * (static_cast<float>(p.g) - 128.0f) + 128.0f);
        p.b = clampByte(factor * (static_cast<float>(p.b) - 128.0f) + 128.0f);
    }
}

void InvertDecorator::applyEffect(ImageBuffer& image) const {
    const float t = clamp(param_, 0.0f, 100.0f) / 100.0f;
    if (t <= 0.0f) {
        return;
    }
    for (Pixel& p : image.pixels()) {
        p.r = clampByte(blendChannel(p.r, 255.0f - p.r, t));
        p.g = clampByte(blendChannel(p.g, 255.0f - p.g, t));
        p.b = clampByte(blendChannel(p.b, 255.0f - p.b, t));
    }
}

void BoxBlurDecorator::applyEffect(ImageBuffer& image) const {
    const int radius = clamp(static_cast<int>(round(param_)), 1, 12);
    const int w = image.width();
    const int h = image.height();
    if (w <= 0 || h <= 0) {
        return;
    }

    ImageBuffer temp(w, h);
    const int window = radius * 2 + 1;

    // Horizontal pass using sliding window sum
    for (int y = 0; y < h; ++y) {
        int sumR = 0, sumG = 0, sumB = 0;
        for (int dx = -radius; dx <= radius; ++dx) {
            const Pixel s = image.sampleClamped(dx, y);
            sumR += s.r;
            sumG += s.g;
            sumB += s.b;
        }
        for (int x = 0; x < w; ++x) {
            temp.at(x, y) = Pixel{
                clampByte(sumR / window),
                clampByte(sumG / window),
                clampByte(sumB / window),
                image.at(x, y).a
            };
            const Pixel outgoing = image.sampleClamped(x - radius, y);
            const Pixel incoming = image.sampleClamped(x + radius + 1, y);
            sumR += incoming.r - outgoing.r;
            sumG += incoming.g - outgoing.g;
            sumB += incoming.b - outgoing.b;
        }
    }

    // Vertical pass using sliding window sum
    for (int x = 0; x < w; ++x) {
        int sumR = 0, sumG = 0, sumB = 0;
        for (int dy = -radius; dy <= radius; ++dy) {
            const Pixel s = temp.sampleClamped(x, dy);
            sumR += s.r;
            sumG += s.g;
            sumB += s.b;
        }
        for (int y = 0; y < h; ++y) {
            image.at(x, y) = Pixel{
                clampByte(sumR / window),
                clampByte(sumG / window),
                clampByte(sumB / window),
                temp.at(x, y).a
            };
            const Pixel outgoing = temp.sampleClamped(x, y - radius);
            const Pixel incoming = temp.sampleClamped(x, y + radius + 1);
            sumR += incoming.r - outgoing.r;
            sumG += incoming.g - outgoing.g;
            sumB += incoming.b - outgoing.b;
        }
    }
}

void VignetteDecorator::applyEffect(ImageBuffer& image) const {
    const float strength = clamp(param_, 0.0f, 100.0f) / 100.0f;
    if (strength <= 0.0f) {
        return;
    }
    const int w = image.width();
    const int h = image.height();
    const float cx = w * 0.5f;
    const float cy = h * 0.5f;
    const float maxDistSq = cx * cx + cy * cy;

    for (int y = 0; y < h; ++y) {
        const float dy = static_cast<float>(y) - cy;
        for (int x = 0; x < w; ++x) {
            const float dx = static_cast<float>(x) - cx;
            const float normDistSq = (dx * dx + dy * dy) / maxDistSq;
            const float attenuation = clamp(1.0f - strength * 1.15f * normDistSq, 0.05f, 1.0f);
            Pixel& p = image.at(x, y);
            p.r = clampByte(p.r * attenuation);
            p.g = clampByte(p.g * attenuation);
            p.b = clampByte(p.b * attenuation);
        }
    }
}

void PixelateDecorator::applyEffect(ImageBuffer& image) const {
    const int blockSize = clamp(static_cast<int>(round(param_)), 2, 24);
    const int w = image.width();
    const int h = image.height();

    for (int by = 0; by < h; by += blockSize) {
        const int yEnd = min(h, by + blockSize);
        for (int bx = 0; bx < w; bx += blockSize) {
            const int xEnd = min(w, bx + blockSize);
            int sumR = 0, sumG = 0, sumB = 0, count = 0;
            for (int y = by; y < yEnd; ++y) {
                for (int x = bx; x < xEnd; ++x) {
                    const Pixel& p = image.at(x, y);
                    sumR += p.r;
                    sumG += p.g;
                    sumB += p.b;
                    ++count;
                }
            }
            const Pixel avg{
                clampByte(sumR / count),
                clampByte(sumG / count),
                clampByte(sumB / count),
                255
            };
            for (int y = by; y < yEnd; ++y) {
                for (int x = bx; x < xEnd; ++x) {
                    image.at(x, y) = avg;
                }
            }
        }
    }
}

void FrameBorderDecorator::applyEffect(ImageBuffer& image) const {
    const int thickness = clamp(static_cast<int>(round(param_)), 4, 40);
    const int w = image.width();
    const int h = image.height();
    const int innerLip = max(2, thickness / 5);

    const Pixel outerColor{22, 24, 30, 255};
    const Pixel innerColor{232, 224, 210, 255};

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int distEdge = min({x, y, w - 1 - x, h - 1 - y});
            if (distEdge < thickness - innerLip) {
                image.at(x, y) = outerColor;
            } else if (distEdge < thickness) {
                image.at(x, y) = innerColor;
            }
        }
    }
}

void WatermarkDecorator::applyEffect(ImageBuffer& image) const {
    const float opacity = clamp(param_, 10.0f, 100.0f) / 100.0f;
    const int w = image.width();
    const int h = image.height();
    const char* text = "PIXELFORGE";
    const int len = 10;
    const int scale = max(2, min(w, h) / 180);
    const int charW = 5 * scale;
    const int charH = 7 * scale;
    const int spacing = scale * 2;
    const int totalW = len * charW + (len - 1) * spacing;
    const int padX = max(14, w / 28);
    const int padY = max(14, h / 28);

    const int startX = w - padX - totalW;
    const int startY = h - padY - charH;

    for (int i = 0; i < len; ++i) {
        const Glyph5x7* glyph = findGlyph(text[i]);
        if (!glyph) {
            continue;
        }
        const int gx = startX + i * (charW + spacing);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if ((glyph->rows[row] >> (4 - col)) & 1U) {
                    const int px = gx + col * scale;
                    const int py = startY + row * scale;
                    drawScaledPixel(image, px + 1, py + 1, scale, Pixel{12, 14, 18, 255}, opacity * 0.65f);
                    drawScaledPixel(image, px, py, scale, Pixel{245, 248, 255, 255}, opacity);
                }
            }
        }
    }
}

}  // namespace pixelforge
