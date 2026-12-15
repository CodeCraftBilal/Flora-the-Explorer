#ifndef FLORATHEEXPLORER_ASSETS_ASSETMANAGER_H
#define FLORATHEEXPLORER_ASSETS_ASSETMANAGER_H

#include <android/asset_manager.h>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "graphics/BitmapFont.h"
#include "graphics/TextureAsset.h"

namespace flora {

class AssetManager {
public:
    AssetManager() = default;
    ~AssetManager() = default;

    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    void init(AAssetManager* androidAssets);

    void onGlContextCreated();
    void onGlContextDestroyed();

    std::shared_ptr<TextureAsset> getTexture(const std::string& assetPath);
    const BitmapFont& font() const { return font_; }

    bool readBinaryFile(const std::string& assetPath, std::vector<uint8_t>& outBytes) const;

    AAssetManager* raw() const { return androidAssets_; }

private:
    AAssetManager* androidAssets_ = nullptr;
    std::unordered_map<std::string, std::shared_ptr<TextureAsset>> textures_;
    std::shared_ptr<TextureAsset> fallbackWhite_;
    BitmapFont font_;
    bool glReady_ = false;
};

} // namespace flora

#endif // FLORATHEEXPLORER_ASSETS_ASSETMANAGER_H
