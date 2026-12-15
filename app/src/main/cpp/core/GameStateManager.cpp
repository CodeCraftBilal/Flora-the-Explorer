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

void GameStateManager::setHighestUnlockedStage(int stage) {
    highestUnlockedStage_ = std::clamp(stage, 1, kTotalStages);
}

bool GameStateManager::isStageUnlocked(int stage) const {
    return stage >= 1 && stage <= highestUnlockedStage_;
}

bool GameStateManager::isStageCompleted(int stage) const {
    if (stage < 1 || stage > kTotalStages) return false;
    return stageStars_[static_cast<size_t>(stage - 1)] != 0;
}

int GameStateManager::totalStarsEarned() const {
    int count = 0;
    for (uint8_t s : stageStars_) {
        if (s != 0) ++count;
    }
    return count;
}

bool GameStateManager::hasSavedProgress() const {
    return highestUnlockedStage_ > 1 || totalStarsEarned() > 0;
}

void GameStateManager::setStageStars(const std::array<uint8_t, kTotalStages>& stars) {
    stageStars_ = stars;
}

void GameStateManager::startNewCampaign() {
    currentStage_ = 1;
    highestUnlockedStage_ = 1;
    stageStars_.fill(0);
    starsBeforeFailure_ = 0;
    lastCompletedStage_ = 1;
    gameplayPaused_ = false;
}

void GameStateManager::completeStage(int stage) {
    int clamped = std::clamp(stage, 1, kTotalStages);
    stageStars_[static_cast<size_t>(clamped - 1)] = 1;
    lastCompletedStage_ = clamped;
    if (clamped < kTotalStages && highestUnlockedStage_ < clamped + 1) {
        highestUnlockedStage_ = clamped + 1;
    }
}

void GameStateManager::failStageAndRestartCampaign() {
    starsBeforeFailure_ = totalStarsEarned();
    currentStage_ = 1;
    highestUnlockedStage_ = 1;
    stageStars_.fill(0);
    gameplayPaused_ = false;
}

} // namespace flora
