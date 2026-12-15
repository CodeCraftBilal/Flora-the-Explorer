#ifndef FLORATHEEXPLORER_GAMEPLAY_GAMEPLAYCONTROLLER_H
#define FLORATHEEXPLORER_GAMEPLAY_GAMEPLAYCONTROLLER_H

#include <array>
#include <cstddef>

#include "gameplay/MissionManager.h"
#include "gameplay/RandomizationManager.h"
#include "graphics/Types.h"

namespace flora {

enum class GameplayEventType {
    None,
    CorrectCollect,
    WrongTap,
    MissionComplete,
    MissionFailed
};

enum class GameplayOutcome {
    InProgress,
    Won,
    Lost
};

struct BubbleEntity {
    bool active = false;
    bool popping = false;
    int plantId = 0;
    bool isTarget = false;
    int slotIndex = -1;

    Vec2 basePos{};
    Vec2 currentPos{};
    float radius = 72.0f;

    float age = 0.0f;
    float lifetime = 4.2f;
    float popTimer = 0.0f;
    float wrongShakeTimer = 0.0f;
    float phase = 0.0f;
    float driftAmpX = 14.0f;
    float driftAmpY = 12.0f;
};

struct GameplayTapResult {
    GameplayEventType event = GameplayEventType::None;
    Vec2 pos{};
    int plantId = -1;
    int collectedCount = 0;
    int requiredCount = 0;
    int consecutiveWrong = 0;
};

class GameplayController {
public:
    static constexpr size_t kMaxBubbles = 10;
    static constexpr int kSlotCount = 11;

    GameplayController() = default;

    void startMission(const StageMission& mission, RandomizationManager& rng);

    // Advances timer, floating bubble motion, wave respawns, and checks timeout
    GameplayEventType update(float dt, RandomizationManager& rng);

    // Handles a tap in virtual 1280x720 coordinates
    GameplayTapResult handleTap(Vec2 virtualPos);

    const StageMission& mission() const { return mission_; }
    const std::array<BubbleEntity, kMaxBubbles>& bubbles() const { return bubbles_; }

    int collectedCount() const { return collectedCount_; }
    int requiredCount() const { return mission_.requiredCount; }
    float remainingTime() const { return remainingTime_; }
    float timeLimit() const { return mission_.timeLimitSeconds; }
    int consecutiveWrong() const { return consecutiveWrong_; }
    GameplayOutcome outcome() const { return outcome_; }

private:
    void refillBubbles(RandomizationManager& rng, bool initialWave);
    bool spawnBubbleInSlot(int slotIdx, bool forceTarget, RandomizationManager& rng, bool staggerAge);
    int pickRandomPlant(bool wantTarget, RandomizationManager& rng) const;
    bool isSlotOccupied(int slotIdx) const;

    StageMission mission_{};
    std::array<BubbleEntity, kMaxBubbles> bubbles_{};

    int collectedCount_ = 0;
    int consecutiveWrong_ = 0;
    float remainingTime_ = 30.0f;
    float spawnCooldown_ = 0.0f;
    GameplayOutcome outcome_ = GameplayOutcome::InProgress;
};

} // namespace flora

#endif // FLORATHEEXPLORER_GAMEPLAY_GAMEPLAYCONTROLLER_H
