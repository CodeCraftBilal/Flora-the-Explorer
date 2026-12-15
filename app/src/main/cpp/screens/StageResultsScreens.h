#ifndef FLORATHEEXPLORER_SCREENS_STAGERESULTSSCREENS_H
#define FLORATHEEXPLORER_SCREENS_STAGERESULTSSCREENS_H

#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

// Screen 10: Successful Stage Screen (Figure 12 — +1 Star & Next Stage)
class StageSuccessScreen : public IScreen {
public:
    explicit StageSuccessScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    GameEngine& engine_;
    CartoonButton stageListBtn_;
    CartoonButton nextStageBtn_;
    float elapsed_ = 0.0f;
};

// Screen 11: Failed Game Screen (Figure 13 — shows acquired stars, restarts at Stage 1)
class GameFailedScreen : public IScreen {
public:
    explicit GameFailedScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    GameEngine& engine_;
    CartoonButton retryBtn_;
    CartoonButton homeBtn_;
    float elapsed_ = 0.0f;
};

// Screen 12: Final Victory Screen (Figure 14 — all 10 Stars!)
class FinalVictoryScreen : public IScreen {
public:
    explicit FinalVictoryScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    GameEngine& engine_;
    CartoonButton playAgainBtn_;
    CartoonButton stagesBtn_;
    CartoonButton homeBtn_;
    float elapsed_ = 0.0f;
    float confettiTimer_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_STAGERESULTSSCREENS_H
