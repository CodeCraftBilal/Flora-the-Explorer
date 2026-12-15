#ifndef FLORATHEEXPLORER_SCREENS_MISSIONINTROSCREEN_H
#define FLORATHEEXPLORER_SCREENS_MISSIONINTROSCREEN_H

#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

class MissionIntroScreen : public IScreen {
public:
    explicit MissionIntroScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    GameEngine& engine_;

    CartoonButton backBtn_;
    CartoonButton startBtn_;

    float elapsed_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_MISSIONINTROSCREEN_H
