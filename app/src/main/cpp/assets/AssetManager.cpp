#include "assets/AssetManager.h"

#include "AndroidOut.h"

namespace flora {

void AssetManager::init(AAssetManager* androidAssets) {
    androidAssets_ = androidAssets;
    font_.loadMetrics(androidAssets_, "images/ui/font_metrics.txt");
}

void AssetManager::onGlContextCreated() {
    textures_.clear();
    glReady_ = true;
    fallbackWhite_ = TextureAsset::createSolidWhite();
    font_.setAtlasTexture(getTexture("images/ui/font_atlas.png"));

    // Pre-warm core UI textures for instant zero-hitch rendering
    getTexture("images/ui/title_logo.png");
    getTexture("images/ui/particle_sparkle.png");
    getTexture("images/ui/cloud_puff.png");
    getTexture("images/ui/butterfly.png");
}

void AssetManager::onGlContextDestroyed() {
    glReady_ = false;
    font_.setAtlasTexture(nullptr);
    textures_.clear();
    fallbackWhite_.reset();
}

std::shared_ptr<TextureAsset> AssetManager::getTexture(const std::string& assetPath) {
    auto it = textures_.find(assetPath);
    if (it != textures_.end()) {
        return it->second;
    }

    if (!glReady_) {
        return nullptr;
    }

    auto loaded = TextureAsset::loadFromAssets(androidAssets_, assetPath);
    if (!loaded) {
        return fallbackWhite_;
    }
    textures_.emplace(assetPath, loaded);
    return loaded;
}

bool AssetManager::readBinaryFile(const std::string& assetPath, std::vector<uint8_t>& outBytes) const {
    outBytes.clear();
    if (!androidAssets_) return false;

    AAsset* asset = AAssetManager_open(androidAssets_, assetPath.c_str(), AASSET_MODE_BUFFER);
    if (!asset) {
        return false;
    }

    off_t length = AAsset_getLength(asset);
    if (length <= 0) {
        AAsset_close(asset);
        return false;
    }

    outBytes.resize(static_cast<size_t>(length));
    int readBytes = AAsset_read(asset, outBytes.data(), static_cast<size_t>(length));
    AAsset_close(asset);

    if (readBytes != length) {
        outBytes.clear();
        return false;
    }
    return true;
}

} // namespace flora
