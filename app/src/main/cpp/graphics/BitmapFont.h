#ifndef FLORATHEEXPLORER_GRAPHICS_BITMAPFONT_H
#define FLORATHEEXPLORER_GRAPHICS_BITMAPFONT_H

#include <android/asset_manager.h>
#include <array>
#include <memory>
#include <string_view>

#include "graphics/Renderer.h"
#include "graphics/TextureAsset.h"
#include "graphics/Types.h"

namespace flora {

enum class TextAlign {
    Left,
    Center,
    Right
};

class BitmapFont {
public:
    BitmapFont();

    void loadMetrics(AAssetManager* assetManager, const char* metricsAssetPath);
    void setAtlasTexture(std::shared_ptr<TextureAsset> atlasTex) { atlasTex_ = std::move(atlasTex); }

    bool isReady() const { return atlasTex_ != nullptr; }

    float measureWidth(std::string_view text, float fontSize, float extraTracking = 0.0f) const;

    // Draws text aligned horizontally around x, vertically centered on centerY
    void drawText(
            Renderer& renderer,
            std::string_view text,
            float x,
            float centerY,
            float fontSize,
            const Color& color = Color::White(),
            TextAlign align = TextAlign::Center,
            float extraTracking = 0.0f) const;

private:
    float getAdvance(unsigned char ch) const;

    std::shared_ptr<TextureAsset> atlasTex_;
    std::array<float, 128> advances_{};
};

} // namespace flora

#endif // FLORATHEEXPLORER_GRAPHICS_BITMAPFONT_H
