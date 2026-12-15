#ifndef FLORATHEEXPLORER_CORE_GAMESTATEMANAGER_H
#define FLORATHEEXPLORER_CORE_GAMESTATEMANAGER_H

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

    int runStarsEarned() const { return runStarsEarned_; }
    void setRunStarsEarned(int stars);

    int starsBeforeFailure() const { return starsBeforeFailure_; }
    void setStarsBeforeFailure(int stars) { starsBeforeFailure_ = stars; }

    bool isGameplayPaused() const { return gameplayPaused_; }
    void setGameplayPaused(bool paused) { gameplayPaused_ = paused; }

private:
    PlantCategory learningCategory_ = PlantCategory::Flowers;
    int learningIndex_ = 0;

    int currentStage_ = 1;
    int runStarsEarned_ = 0;
    int starsBeforeFailure_ = 0;
    bool gameplayPaused_ = false;
};

} // namespace flora

#endif // FLORATHEEXPLORER_CORE_GAMESTATEMANAGER_H
