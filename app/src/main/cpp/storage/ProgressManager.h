#ifndef FLORATHEEXPLORER_STORAGE_PROGRESSMANAGER_H
#define FLORATHEEXPLORER_STORAGE_PROGRESSMANAGER_H

#include <array>
#include <cstdint>
#include <string>

#include "core/GameStateManager.h"

namespace flora {

struct SaveData {
    int highestUnlockedStage = 1;
    std::array<uint8_t, GameStateManager::kTotalStages> stageStars{};
    bool musicEnabled = true;
    bool sfxEnabled = true;
    bool voiceEnabled = true;
};

/**
 * Atomic local file persistence manager storing stage progress, earned stars,
 * and audio preferences inside Android's private internalDataPath.
 */
class ProgressManager {
public:
    ProgressManager() = default;

    void init(const char* internalDataPath);

    bool load(SaveData& outData) const;
    bool save(const SaveData& data) const;

    bool isInitialized() const { return !saveFilePath_.empty(); }

private:
    std::string saveFilePath_;
    std::string tempFilePath_;
};

} // namespace flora

#endif // FLORATHEEXPLORER_STORAGE_PROGRESSMANAGER_H
