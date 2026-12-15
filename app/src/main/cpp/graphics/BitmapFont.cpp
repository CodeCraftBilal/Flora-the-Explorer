#include "graphics/BitmapFont.h"

#include <sstream>
#include <string>

namespace flora {

BitmapFont::BitmapFont() {
    advances_.fill(0.56f);
    advances_[' '] = 0.34f;
    advances_['I'] = 0.36f;
    advances_['i'] = 0.30f;
    advances_['l'] = 0.30f;
    advances_['W'] = 0.84f;
    advances_['M'] = 0.76f;
}

void BitmapFont::loadMetrics(AAssetManager* assetManager, const char* metricsAssetPath) {
    if (!assetManager || !metricsAssetPath) return;

    AAsset* asset = AAssetManager_open(assetManager, metricsAssetPath, AASSET_MODE_BUFFER);
    if (!asset) return;

    size_t len = static_cast<size_t>(AAsset_getLength(asset));
    const char* buf = static_cast<const char*>(AAsset_getBuffer(asset));
    if (buf && len > 0) {
        std::string content(buf, len);
        std::istringstream iss(content);
        int code = 0;
        float adv = 0.0f;
        while (iss >> code >> adv) {
            if (code >= 0 && code < 128) {
                advances_[static_cast<size_t>(code)] = adv;
            }
        }
    }
    AAsset_close(asset);
}

float BitmapFont::getAdvance(unsigned char ch) const {
    if (ch < 32 || ch >= 128) return 0.50f;
    return advances_[ch];
}

float BitmapFont::measureWidth(std::string_view text, float fontSize, float extraTracking) const {
    if (text.empty()) return 0.0f;
    float total = 0.0f;
    for (size_t i = 0; i < text.size(); ++i) {
        auto ch = static_cast<unsigned char>(text[i]);
        total += getAdvance(ch) * fontSize;
        if (i + 1 < text.size()) {
            total += extraTracking;
        }
    }
    return total;
}

void BitmapFont::drawText(
        Renderer& renderer,
        std::string_view text,
        float x,
        float centerY,
        float fontSize,
        const Color& color,
        TextAlign align,
        float extraTracking) const {
    if (!atlasTex_ || text.empty()) return;

    float totalW = measureWidth(text, fontSize, extraTracking);
    float penX = x;
    if (align == TextAlign::Center) {
        penX = x - totalW * 0.5f;
    } else if (align == TextAlign::Right) {
        penX = x - totalW;
    }

    // Atlas layout: 16 cols x 8 rows (1024x1024, cell = 64x128, nominal height = 0.74 * cellH)
    constexpr float kDu = 1.0f / 16.0f;
    constexpr float kDv = 1.0f / 8.0f;
    constexpr float kPadU = 0.5f / 1024.0f;
    constexpr float kPadV = 0.5f / 1024.0f;

    float cellDrawH = fontSize / 0.74f;
    float cellDrawW = cellDrawH * 0.5f;
    float topY = centerY - cellDrawH * 0.5f;

    for (size_t i = 0; i < text.size(); ++i) {
        auto ch = static_cast<unsigned char>(text[i]);
        float advPx = getAdvance(ch) * fontSize;

        if (ch > 32 && ch < 128) {
            int idx = static_cast<int>(ch) - 32;
            int col = idx % 16;
            int row = idx / 16;

            float u0 = col * kDu + kPadU;
            float v0 = row * kDv + kPadV;
            float u1 = (col + 1) * kDu - kPadU;
            float v1 = (row + 1) * kDv - kPadV;

            float glyphQuadX = penX + advPx * 0.5f - cellDrawW * 0.5f;
            renderer.drawSpriteUV(*atlasTex_, glyphQuadX, topY, cellDrawW, cellDrawH, u0, v0, u1, v1, color);
        }

        penX += advPx + extraTracking;
    }
}

} // namespace flora
