#ifndef FLORATHEEXPLORER_SCREENS_STAGESELECTIONSCREEN_H
#define FLORATHEEXPLORER_SCREENS_STAGESELECTIONSCREEN_H

#include <array>

#include "core/GameStateManager.h"
#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

class StageSelectionScreen : public IScreen {
public:
    explicit StageSelectionScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    void refreshStageButtons();

    GameEngine& engine_;

    std::array<CartoonButton, GameStateManager::kTotalStages> stageBtns_{};
    CartoonButton backBtn_;
    CartoonButton homeBtn_;

    float elapsed_ = 0.0f;
    float lockedHintTimer_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_STAGESELECTIONSCREEN_H
