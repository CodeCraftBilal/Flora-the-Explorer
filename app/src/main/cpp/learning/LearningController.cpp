#include "learning/LearningController.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace flora {

void LearningController::openCategory(PlantCategory category, int startIndex) {
    category_ = category;
    int count = PlantCatalog::categoryCount(category_);
    index_ = ((startIndex % count) + count) % count;
    resetAnimations();
}

void LearningController::nextPlant() {
    int count = PlantCatalog::categoryCount(category_);
    index_ = (index_ + 1) % count;
    resetAnimations();
}

void LearningController::prevPlant() {
    int count = PlantCatalog::categoryCount(category_);
    index_ = (index_ - 1 + count) % count;
    resetAnimations();
}

void LearningController::resetAnimations() {
    cardEnterTimer_ = 0.0f;
    plantTapTimer_ = 0.0f;
    letterTimers_.fill(0.0f);
    spellingOut_ = false;
    spellCursor_ = 0;
    spellStepTimer_ = 0.0f;
}

void LearningController::triggerPlantBounce() {
    plantTapTimer_ = 0.45f;
}

void LearningController::triggerSpellOut() {
    letterTimers_.fill(0.0f);
    spellingOut_ = true;
    spellCursor_ = 0;
    spellStepTimer_ = 0.0f;
    plantTapTimer_ = 0.45f;
}

char LearningController::tapLetter(size_t letterIdx) {
    const char* spelling = currentPlant().spelling;
    size_t len = std::strlen(spelling);
    if (letterIdx >= len || letterIdx >= kMaxLetters) {
        return '\0';
    }
    char ch = spelling[letterIdx];
    if (ch == ' ' || ch == '-') {
        return '\0';
    }
    letterTimers_[letterIdx] = 0.50f;
    return ch;
}

void LearningController::update(float dt) {
    if (cardEnterTimer_ < 0.40f) {
        cardEnterTimer_ = std::min(0.40f, cardEnterTimer_ + dt);
    }

    if (plantTapTimer_ > 0.0f) {
        plantTapTimer_ = std::max(0.0f, plantTapTimer_ - dt);
    }

    for (float& t : letterTimers_) {
        if (t > 0.0f) {
            t = std::max(0.0f, t - dt);
        }
    }

    if (spellingOut_) {
        const char* spelling = currentPlant().spelling;
        size_t len = std::min(std::strlen(spelling), kMaxLetters);
        spellStepTimer_ -= dt;
        while (spellingOut_ && spellStepTimer_ <= 0.0f) {
            while (spellCursor_ < len && (spelling[spellCursor_] == ' ' || spelling[spellCursor_] == '-')) {
                ++spellCursor_;
            }
            if (spellCursor_ >= len) {
                spellingOut_ = false;
                break;
            }
            letterTimers_[spellCursor_] = 0.55f;
            ++spellCursor_;
            spellStepTimer_ = 0.24f;
        }
    }
}

const PlantInfo& LearningController::currentPlant() const {
    return PlantCatalog::byCategoryIndex(category_, index_);
}

float LearningController::cardPopScale() const {
    float p = std::clamp(cardEnterTimer_ / 0.35f, 0.0f, 1.0f);
    return 0.86f + 0.14f * (1.0f - std::pow(1.0f - p, 3.0f));
}

float LearningController::plantBounceScale() const {
    if (plantTapTimer_ <= 0.0f) return 1.0f;
    float norm = plantTapTimer_ / 0.45f;
    return 1.0f + 0.16f * std::sin(norm * 3.1415926f);
}

float LearningController::letterJumpOffset(size_t letterIdx) const {
    if (letterIdx >= kMaxLetters || letterTimers_[letterIdx] <= 0.0f) return 0.0f;
    float norm = letterTimers_[letterIdx] / 0.55f;
    return -18.0f * std::sin(std::min(1.0f, norm) * 3.1415926f);
}

bool LearningController::isLetterHighlighted(size_t letterIdx) const {
    return letterIdx < kMaxLetters && letterTimers_[letterIdx] > 0.05f;
}

} // namespace flora
