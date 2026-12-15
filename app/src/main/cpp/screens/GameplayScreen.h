#ifndef FLORATHEEXPLORER_SCREENS_GAMEPLAYSCREEN_H
#define FLORATHEEXPLORER_SCREENS_GAMEPLAYSCREEN_H

#include <array>
#include <string>

#include "agent/CompanionWidget.h"
#include "agent/FloraAgentFSM.h"
#include "gameplay/GameplayController.h"
#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

class GameplayScreen : public IScreen {
public:
    explicit GameplayScreen(GameEngine& engine);

    void onEnter() override;
    void onExit() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    struct FeedbackPopup {
        bool active = false;
        Vec2 pos{};
        std::string text;
        Color color = Color::Gold();
        float life = 0.0f;
        float maxLife = 0.85f;
    };

    void spawnPopup(Vec2 pos, const char* text, const Color& color);
    void handleOutcomeTransition();
    void renderHud(Renderer& renderer);
    void renderBubbles(Renderer& renderer);
    void renderPauseOverlay(Renderer& renderer);

    GameEngine& engine_;
    GameplayController controller_;

    // Pure table-driven 7-state Finite State Machine agent & its visual presenter
    FloraAgentFSM agentFsm_;
    CompanionWidget companionWidget_;

    CartoonButton pauseBtn_;
    CartoonButton resumeBtn_;
    CartoonButton pauseStagesBtn_;
    CartoonButton pauseMenuBtn_;

    std::array<FeedbackPopup, 8> popups_{};
    size_t popupCursor_ = 0;

    float elapsed_ = 0.0f;
    float endDelayTimer_ = 0.0f;
    bool endTriggered_ = false;
    bool outcomeTransitioned_ = false;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_GAMEPLAYSCREEN_H
