#ifndef FLORATHEEXPLORER_LEARNING_LEARNINGCONTROLLER_H
#define FLORATHEEXPLORER_LEARNING_LEARNINGCONTROLLER_H

#include <array>
#include <cstddef>

#include "data/PlantCatalog.h"

namespace flora {

class LearningController {
public:
    static constexpr size_t kMaxLetters = 24;

    LearningController() = default;

    void openCategory(PlantCategory category, int startIndex = 0);
    void nextPlant();
    void prevPlant();

    void triggerPlantBounce();
    void triggerSpellOut();
    char tapLetter(size_t letterIdx);

    void update(float dt);

    PlantCategory category() const { return category_; }
    int index() const { return index_; }
    int totalInCategory() const { return PlantCatalog::categoryCount(category_); }
    const PlantInfo& currentPlant() const;

    float cardPopScale() const;
    float plantBounceScale() const;
    float letterJumpOffset(size_t letterIdx) const;
    bool isLetterHighlighted(size_t letterIdx) const;

private:
    void resetAnimations();

    PlantCategory category_ = PlantCategory::Flowers;
    int index_ = 0;

    float cardEnterTimer_ = 0.0f;
    float plantTapTimer_ = 0.0f;

    std::array<float, kMaxLetters> letterTimers_{};
    bool spellingOut_ = false;
    size_t spellCursor_ = 0;
    float spellStepTimer_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_LEARNING_LEARNINGCONTROLLER_H
