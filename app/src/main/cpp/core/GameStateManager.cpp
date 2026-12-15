#include "core/GameStateManager.h"

#include <algorithm>

namespace flora {

void GameStateManager::setLearningIndex(int index) {
    if (index < 0) {
        learningIndex_ = 9;
    } else if (index >= 10) {
        learningIndex_ = 0;
    } else {
        learningIndex_ = index;
    }
}

void GameStateManager::setCurrentStage(int stage) {
    currentStage_ = std::clamp(stage, 1, kTotalStages);
}

void GameStateManager::setRunStarsEarned(int stars) {
    runStarsEarned_ = std::clamp(stars, 0, kTotalStages);
}

} // namespace flora
