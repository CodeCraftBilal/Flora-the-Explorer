#ifndef FLORATHEEXPLORER_GRAPHICS_TEXTUREASSET_H
#define FLORATHEEXPLORER_GRAPHICS_TEXTUREASSET_H

#include <GLES3/gl3.h>
#include <android/asset_manager.h>
#include <cstdint>
#include <memory>
#include <string>

namespace flora {

class TextureAsset {
public:
    static std::shared_ptr<TextureAsset> loadFromAssets(
            AAssetManager* assetManager,
            const std::string& assetPath);

    static std::shared_ptr<TextureAsset> createSolidWhite();

    ~TextureAsset();

    TextureAsset(const TextureAsset&) = delete;
    TextureAsset& operator=(const TextureAsset&) = delete;

    GLuint getTextureId() const { return textureId_; }
    int32_t getWidth() const { return width_; }
    int32_t getHeight() const { return height_; }

private:
    TextureAsset(GLuint textureId, int32_t width, int32_t height)
            : textureId_(textureId), width_(width), height_(height) {}

    GLuint textureId_ = 0;
    int32_t width_ = 0;
    int32_t height_ = 0;
};

} // namespace flora

#endif // FLORATHEEXPLORER_GRAPHICS_TEXTUREASSET_H
