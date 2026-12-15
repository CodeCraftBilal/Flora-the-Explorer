#ifndef FLORATHEEXPLORER_SCREENS_SPLASHSCREEN_H
#define FLORATHEEXPLORER_SCREENS_SPLASHSCREEN_H

#include "screens/IScreen.h"

namespace flora {

class GameEngine;

class SplashScreen : public IScreen {
public:
    explicit SplashScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;

private:
    GameEngine& engine_;
    float elapsed_ = 0.0f;
    bool transitioned_ = false;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_SPLASHSCREEN_H
