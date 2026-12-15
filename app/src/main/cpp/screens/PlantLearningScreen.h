#ifndef FLORATHEEXPLORER_SCREENS_PLANTLEARNINGSCREEN_H
#define FLORATHEEXPLORER_SCREENS_PLANTLEARNINGSCREEN_H

#include "core/GameStateManager.h"
#include "learning/LearningController.h"
#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

class PlantLearningScreen : public IScreen {
public:
    PlantLearningScreen(GameEngine& engine, PlantCategory category);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    void computeSpellingLayout(
            float& outStartX,
            float& outStepX,
            float& outFontSize,
            size_t& outLen) const;

    GameEngine& engine_;
    PlantCategory category_;
    LearningController controller_;

    CartoonButton categoryListBtn_;
    CartoonButton homeBtn_;
    CartoonButton prevBtn_;
    CartoonButton nextBtn_;
    CartoonButton speakBtn_;

    float elapsed_ = 0.0f;
    float floraCheerTimer_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_PLANTLEARNINGSCREEN_H
