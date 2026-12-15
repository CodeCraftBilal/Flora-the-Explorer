#include "gameplay/GameplayController.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "data/PlantCatalog.h"

namespace flora {

namespace {

// 11 well-spaced candidate spawn slots completely clear of top HUD & bottom-left Flora agent
constexpr std::array<Vec2, GameplayController::kSlotCount> kSpawnSlots = {{
    {380.0f, 222.0f},
    {620.0f, 218.0f},
    {860.0f, 222.0f},
    {1100.0f, 226.0f},

    {465.0f, 384.0f},
    {715.0f, 378.0f},
    {965.0f, 384.0f},
    {1165.0f, 392.0f},

    {435.0f, 542.0f},
    {685.0f, 546.0f},
    {925.0f, 540.0f}
}};

} // namespace

void GameplayController::startMission(const StageMission& mission, RandomizationManager& rng) {
    mission_ = mission;
    collectedCount_ = 0;
    consecutiveWrong_ = 0;
    remainingTime_ = mission_.timeLimitSeconds;
    spawnCooldown_ = 0.0f;
    outcome_ = GameplayOutcome::InProgress;

    for (auto& b : bubbles_) {
        b = BubbleEntity{};
    }

    refillBubbles(rng, true);
}

bool GameplayController::isSlotOccupied(int slotIdx) const {
    for (const auto& b : bubbles_) {
        if (b.active && !b.popping && b.slotIndex == slotIdx) {
            return true;
        }
    }
    return false;
}

int GameplayController::pickRandomPlant(bool wantTarget, RandomizationManager& rng) const {
    if (wantTarget) {
        if (mission_.type == MissionType::SpecificPlant) {
            return mission_.targetPlantId;
        }
        int base = (mission_.type == MissionType::CategoryFlowers)
                ? 0
                : static_cast<int>(PlantCatalog::kFlowersCount);
        int count = (mission_.type == MissionType::CategoryFlowers)
                ? static_cast<int>(PlantCatalog::kFlowersCount)
                : static_cast<int>(PlantCatalog::kFruitsCount);
        return base + rng.nextInt(0, count - 1);
    }

    // Pick a distractor that does NOT satisfy the current mission
    for (int attempt = 0; attempt < 24; ++attempt) {
        int candidate = rng.nextInt(0, static_cast<int>(PlantCatalog::kTotalCount) - 1);
        if (!MissionManager::matchesMission(mission_, candidate)) {
            return candidate;
        }
    }
    // Deterministic fallback guaranteed not to match
    return (mission_.targetPlantId + 10) % static_cast<int>(PlantCatalog::kTotalCount);
}

bool GameplayController::spawnBubbleInSlot(
        int slotIdx,
        bool forceTarget,
        RandomizationManager& rng,
        bool staggerAge) {
    for (auto& b : bubbles_) {
        if (!b.active) {
            int plantId = pickRandomPlant(forceTarget, rng);
            const Vec2 slot = kSpawnSlots[static_cast<size_t>(slotIdx)];

            b.active = true;
            b.popping = false;
            b.plantId = plantId;
            b.isTarget = MissionManager::matchesMission(mission_, plantId);
            b.slotIndex = slotIdx;

            b.basePos = {
                    slot.x + rng.nextFloat(-20.0f, 20.0f),
                    slot.y + rng.nextFloat(-14.0f, 14.0f)
            };
            b.currentPos = b.basePos;
            b.radius = 74.0f;

            b.lifetime = mission_.bubbleLifetimeSeconds * rng.nextFloat(0.80f, 1.25f);
            b.age = staggerAge ? rng.nextFloat(0.0f, b.lifetime * 0.40f) : 0.0f;
            b.popTimer = 0.0f;
            b.wrongShakeTimer = 0.0f;
            b.phase = rng.nextFloat(0.0f, 6.28318f);
            b.driftAmpX = std::min(22.0f, mission_.bubbleDriftSpeed * 0.52f);
            b.driftAmpY = std::min(18.0f, mission_.bubbleDriftSpeed * 0.46f);
            return true;
        }
    }
    return false;
}

void GameplayController::refillBubbles(RandomizationManager& rng, bool initialWave) {
    int activeCount = 0;
    int activeTargetCount = 0;
    for (const auto& b : bubbles_) {
        if (b.active && !b.popping) {
            ++activeCount;
            if (b.isTarget) ++activeTargetCount;
        }
    }

    int desiredTotal = std::min(mission_.maxSimultaneousBubbles, static_cast<int>(kMaxBubbles));
    int needed = desiredTotal - activeCount;
    if (needed <= 0) return;

    // Collect unoccupied slots and apply Fisher-Yates shuffle
    std::vector<int> freeSlots;
    freeSlots.reserve(kSlotCount);
    for (int s = 0; s < kSlotCount; ++s) {
        if (!isSlotOccupied(s)) {
            freeSlots.push_back(s);
        }
    }
    rng.shuffle(freeSlots);

    int remainingToCollect = std::max(1, mission_.requiredCount - collectedCount_);
    int minDesiredTargets = std::min(remainingToCollect, (desiredTotal >= 6) ? 2 : 1);

    size_t slotCursor = 0;
    for (int i = 0; i < needed && slotCursor < freeSlots.size(); ++i) {
        bool wantTarget = false;
        if (activeTargetCount < minDesiredTargets) {
            wantTarget = true;
        } else if (activeTargetCount < std::min(3, remainingToCollect) && rng.nextInt(0, 100) < 35) {
            wantTarget = true;
        }

        if (spawnBubbleInSlot(freeSlots[slotCursor++], wantTarget, rng, initialWave)) {
            if (wantTarget) ++activeTargetCount;
        }
    }
}

GameplayEventType GameplayController::update(float dt, RandomizationManager& rng) {
    if (outcome_ != GameplayOutcome::InProgress) {
        // Let popping animation finish gracefully
        for (auto& b : bubbles_) {
            if (b.active && b.popping) {
                b.popTimer += dt;
                if (b.popTimer >= 0.25f) b.active = false;
            }
        }
        return GameplayEventType::None;
    }

    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        outcome_ = GameplayOutcome::Lost;
        return GameplayEventType::MissionFailed;
    }

    for (auto& b : bubbles_) {
        if (!b.active) continue;

        if (b.popping) {
            b.popTimer += dt;
            if (b.popTimer >= 0.24f) {
                b.active = false;
            }
            continue;
        }

        b.age += dt;
        if (b.wrongShakeTimer > 0.0f) {
            b.wrongShakeTimer = std::max(0.0f, b.wrongShakeTimer - dt);
        }

        if (b.age >= b.lifetime) {
            b.active = false;
            continue;
        }

        float shakeX = 0.0f;
        if (b.wrongShakeTimer > 0.0f) {
            shakeX = std::sin(b.wrongShakeTimer * 55.0f) * 10.0f;
        }

        b.currentPos.x = b.basePos.x + std::sin(b.age * 1.9f + b.phase) * b.driftAmpX + shakeX;
        b.currentPos.y = b.basePos.y + std::cos(b.age * 2.3f + b.phase) * b.driftAmpY;
    }

    spawnCooldown_ -= dt;
    if (spawnCooldown_ <= 0.0f) {
        refillBubbles(rng, false);
        spawnCooldown_ = 0.32f;
    }

    return GameplayEventType::None;
}

GameplayTapResult GameplayController::handleTap(Vec2 virtualPos) {
    GameplayTapResult result;
    result.collectedCount = collectedCount_;
    result.requiredCount = mission_.requiredCount;
    result.consecutiveWrong = consecutiveWrong_;

    if (outcome_ != GameplayOutcome::InProgress) {
        return result;
    }

    // Check closest bubble within generous touch radius (1.18x visual radius for ages 3-6)
    int hitIndex = -1;
    float bestDistSq = 1e9f;

    for (size_t i = 0; i < bubbles_.size(); ++i) {
        const auto& b = bubbles_[i];
        if (!b.active || b.popping) continue;

        float dx = virtualPos.x - b.currentPos.x;
        float dy = virtualPos.y - b.currentPos.y;
        float distSq = dx * dx + dy * dy;
        float hitR = b.radius * 1.18f;
        if (distSq <= hitR * hitR && distSq < bestDistSq) {
            bestDistSq = distSq;
            hitIndex = static_cast<int>(i);
        }
    }

    if (hitIndex < 0) {
        return result;
    }

    BubbleEntity& hit = bubbles_[static_cast<size_t>(hitIndex)];
    result.pos = hit.currentPos;
    result.plantId = hit.plantId;

    if (hit.isTarget) {
        hit.popping = true;
        hit.popTimer = 0.0f;
        ++collectedCount_;
        consecutiveWrong_ = 0;

        result.collectedCount = collectedCount_;
        result.consecutiveWrong = 0;

        if (collectedCount_ >= mission_.requiredCount) {
            outcome_ = GameplayOutcome::Won;
            result.event = GameplayEventType::MissionComplete;
        } else {
            result.event = GameplayEventType::CorrectCollect;
        }
    } else {
        // Wrong tap: NEVER increments collection counter! Triggers wobble + FSM reaction.
        hit.wrongShakeTimer = 0.45f;
        ++consecutiveWrong_;
        result.consecutiveWrong = consecutiveWrong_;
        result.event = GameplayEventType::WrongTap;
    }

    return result;
}

} // namespace flora
