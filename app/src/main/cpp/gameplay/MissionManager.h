#ifndef FLORATHEEXPLORER_GAMEPLAY_MISSIONMANAGER_H
#define FLORATHEEXPLORER_GAMEPLAY_MISSIONMANAGER_H

#include <string>
#include <vector>

#include "core/GameStateManager.h"
#include "gameplay/RandomizationManager.h"

namespace flora {

enum class MissionType {
    SpecificPlant,
    CategoryFlowers,
    CategoryFruits
};

struct StageMission {
    int stageNumber = 1;
    MissionType type = MissionType::SpecificPlant;
    int targetPlantId = 0;
    PlantCategory targetCategory = PlantCategory::Fruits;

    int requiredCount = 3;
    float timeLimitSeconds = 30.0f;
    int maxSimultaneousBubbles = 4;
    float bubbleLifetimeSeconds = 4.6f;
    float bubbleDriftSpeed = 18.0f;

    std::string instructionText;
    std::string spokenInstruction;
};

class MissionManager {
public:
    MissionManager() = default;

    // Resets shuffled plant deck for a fresh campaign run
    void resetCampaignDeck(RandomizationManager& rng);

    // Generates a randomized, difficulty-scaled mission for stages 1..10
    StageMission generateMissionForStage(int stageNumber, RandomizationManager& rng);

    // Evaluates whether a tapped plant satisfies the active mission
    static bool matchesMission(const StageMission& mission, int plantId);

private:
    int drawNextPlantId(RandomizationManager& rng);

    std::vector<int> plantDeck_;
    size_t deckCursor_ = 0;
};

} // namespace flora

#endif // FLORATHEEXPLORER_GAMEPLAY_MISSIONMANAGER_H
