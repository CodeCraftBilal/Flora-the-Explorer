#ifndef FLORATHEEXPLORER_SCREENS_PLAYMENUSCREEN_H
#define FLORATHEEXPLORER_SCREENS_PLAYMENUSCREEN_H

#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

class PlayMenuScreen : public IScreen {
public:
    explicit PlayMenuScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    GameEngine& engine_;

    CartoonButton startGameBtn_;
    CartoonButton continueGameBtn_;
    CartoonButton selectStageBtn_;
    CartoonButton backBtn_;
    CartoonButton homeBtn_;

    float elapsed_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_PLAYMENUSCREEN_H
