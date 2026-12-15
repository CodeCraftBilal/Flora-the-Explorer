#ifndef FLORATHEEXPLORER_CORE_GAMESTATEMANAGER_H
#define FLORATHEEXPLORER_CORE_GAMESTATEMANAGER_H

#include <array>
#include <cstdint>

namespace flora {

enum class PlantCategory : uint8_t {
    Flowers = 0,
    Fruits = 1
};

class GameStateManager {
public:
    static constexpr int kTotalStages = 10;

    GameStateManager() = default;

    PlantCategory learningCategory() const { return learningCategory_; }
    void setLearningCategory(PlantCategory cat) { learningCategory_ = cat; }

    int learningIndex() const { return learningIndex_; }
    void setLearningIndex(int index);

    int currentStage() const { return currentStage_; }
    void setCurrentStage(int stage);

    int highestUnlockedStage() const { return highestUnlockedStage_; }
    void setHighestUnlockedStage(int stage);

    bool isStageUnlocked(int stage) const;
    bool isStageCompleted(int stage) const;
    int totalStarsEarned() const;
    bool hasSavedProgress() const;

    const std::array<uint8_t, kTotalStages>& stageStars() const { return stageStars_; }
    void setStageStars(const std::array<uint8_t, kTotalStages>& stars);

    // Campaign progression rules (from Flora the Explorer research paper)
    void startNewCampaign();
    void completeStage(int stage);
    void failStageAndRestartCampaign();

    int starsBeforeFailure() const { return starsBeforeFailure_; }
    int lastCompletedStage() const { return lastCompletedStage_; }

    bool isGameplayPaused() const { return gameplayPaused_; }
    void setGameplayPaused(bool paused) { gameplayPaused_ = paused; }

private:
    PlantCategory learningCategory_ = PlantCategory::Flowers;
    int learningIndex_ = 0;

    int currentStage_ = 1;
    int highestUnlockedStage_ = 1;
    std::array<uint8_t, kTotalStages> stageStars_{};

    int starsBeforeFailure_ = 0;
    int lastCompletedStage_ = 1;
    bool gameplayPaused_ = false;
};

} // namespace flora

#endif // FLORATHEEXPLORER_CORE_GAMESTATEMANAGER_H
