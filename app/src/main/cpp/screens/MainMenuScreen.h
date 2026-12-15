#ifndef FLORATHEEXPLORER_SCREENS_MAINMENUSCREEN_H
#define FLORATHEEXPLORER_SCREENS_MAINMENUSCREEN_H

#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

class MainMenuScreen : public IScreen {
public:
    explicit MainMenuScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    void openExitModal();
    void closeExitModal();
    void renderExitConfirmModal(Renderer& renderer);

    GameEngine& engine_;

    CartoonButton playBtn_;
    CartoonButton learnBtn_;
    CartoonButton settingsBtn_;
    CartoonButton exitBtn_;

    CartoonButton confirmStayBtn_;
    CartoonButton confirmQuitBtn_;

    float elapsed_ = 0.0f;
    float floraHappyTimer_ = 0.0f;
    int messageIndex_ = 0;
    float messageCycleTimer_ = 0.0f;

    bool showExitConfirm_ = false;
    float modalAnim_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_MAINMENUSCREEN_H
