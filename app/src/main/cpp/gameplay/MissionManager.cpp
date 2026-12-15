#include "gameplay/MissionManager.h"

#include <algorithm>
#include "data/PlantCatalog.h"

namespace flora {

void MissionManager::resetCampaignDeck(RandomizationManager& rng) {
    plantDeck_ = rng.createShuffledIndices(static_cast<int>(PlantCatalog::kTotalCount));
    deckCursor_ = 0;
}

int MissionManager::drawNextPlantId(RandomizationManager& rng) {
    if (plantDeck_.empty() || deckCursor_ >= plantDeck_.size()) {
        resetCampaignDeck(rng);
    }
    return plantDeck_[deckCursor_++];
}

StageMission MissionManager::generateMissionForStage(int stageNumber, RandomizationManager& rng) {
    int stage = std::clamp(stageNumber, 1, 10);

    StageMission m;
    m.stageNumber = stage;

    // Progressive difficulty curve across all 10 stages
    switch (stage) {
        case 1:
            m.requiredCount = 2;
            m.timeLimitSeconds = 30.0f;
            m.maxSimultaneousBubbles = 4;
            m.bubbleLifetimeSeconds = 4.8f;
            m.bubbleDriftSpeed = 14.0f;
            break;
        case 2:
            m.requiredCount = 3;
            m.timeLimitSeconds = 30.0f;
            m.maxSimultaneousBubbles = 4;
            m.bubbleLifetimeSeconds = 4.5f;
            m.bubbleDriftSpeed = 16.0f;
            break;
        case 3:
            m.requiredCount = 3;
            m.timeLimitSeconds = 28.0f;
            m.maxSimultaneousBubbles = 5;
            m.bubbleLifetimeSeconds = 4.2f;
            m.bubbleDriftSpeed = 19.0f;
            break;
        case 4:
            m.requiredCount = 4;
            m.timeLimitSeconds = 28.0f;
            m.maxSimultaneousBubbles = 5;
            m.bubbleLifetimeSeconds = 4.0f;
            m.bubbleDriftSpeed = 22.0f;
            break;
        case 5:
            m.requiredCount = 4;
            m.timeLimitSeconds = 27.0f;
            m.maxSimultaneousBubbles = 6;
            m.bubbleLifetimeSeconds = 3.8f;
            m.bubbleDriftSpeed = 25.0f;
            break;
        case 6:
            m.requiredCount = 4;
            m.timeLimitSeconds = 26.0f;
            m.maxSimultaneousBubbles = 6;
            m.bubbleLifetimeSeconds = 3.6f;
            m.bubbleDriftSpeed = 28.0f;
            break;
        case 7:
            m.requiredCount = 5;
            m.timeLimitSeconds = 26.0f;
            m.maxSimultaneousBubbles = 6;
            m.bubbleLifetimeSeconds = 3.4f;
            m.bubbleDriftSpeed = 30.0f;
            break;
        case 8:
            m.requiredCount = 5;
            m.timeLimitSeconds = 25.0f;
            m.maxSimultaneousBubbles = 7;
            m.bubbleLifetimeSeconds = 3.2f;
            m.bubbleDriftSpeed = 33.0f;
            break;
        case 9:
            m.requiredCount = 6;
            m.timeLimitSeconds = 25.0f;
            m.maxSimultaneousBubbles = 7;
            m.bubbleLifetimeSeconds = 3.0f;
            m.bubbleDriftSpeed = 36.0f;
            break;
        default: // Stage 10 finale!
            m.requiredCount = 6;
            m.timeLimitSeconds = 24.0f;
            m.maxSimultaneousBubbles = 7;
            m.bubbleLifetimeSeconds = 2.9f;
            m.bubbleDriftSpeed = 38.0f;
            break;
    }

    // Mix specific plant missions with occasional category missions on stages 4 and 7
    // (e.g., "Collect 4 Flowers", "Collect 5 Fruits", "Find 3 Bananas", "Find 4 Sunflowers")
    if (stage == 4) {
        m.type = MissionType::CategoryFlowers;
        m.targetCategory = PlantCategory::Flowers;
        m.targetPlantId = 0; // Sunflower icon showcase
    } else if (stage == 7) {
        m.type = MissionType::CategoryFruits;
        m.targetCategory = PlantCategory::Fruits;
        m.targetPlantId = 10; // Banana icon showcase
    } else {
        m.type = MissionType::SpecificPlant;
        m.targetPlantId = drawNextPlantId(rng);
        m.targetCategory = PlantCatalog::byId(m.targetPlantId).category;
    }

    const char* verb = (rng.nextInt(0, 1) == 0) ? "Collect " : "Find ";
    if (m.type == MissionType::CategoryFlowers) {
        m.instructionText = std::string(verb) + std::to_string(m.requiredCount) + " Flowers";
    } else if (m.type == MissionType::CategoryFruits) {
        m.instructionText = std::string(verb) + std::to_string(m.requiredCount) + " Fruits";
    } else {
        const PlantInfo& info = PlantCatalog::byId(m.targetPlantId);
        const char* noun = (m.requiredCount == 1) ? info.displayName : info.pluralName;
        m.instructionText = std::string(verb) + std::to_string(m.requiredCount) + " " + noun;
    }

    m.spokenInstruction = "Stage " + std::to_string(stage) + ". " + m.instructionText + "!";
    return m;
}

bool MissionManager::matchesMission(const StageMission& mission, int plantId) {
    const PlantInfo& info = PlantCatalog::byId(plantId);
    switch (mission.type) {
        case MissionType::SpecificPlant:
            return plantId == mission.targetPlantId;
        case MissionType::CategoryFlowers:
            return info.category == PlantCategory::Flowers;
        case MissionType::CategoryFruits:
            return info.category == PlantCategory::Fruits;
    }
    return false;
}

} // namespace flora
