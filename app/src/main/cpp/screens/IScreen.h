#ifndef FLORATHEEXPLORER_SCREENS_ISCREEN_H
#define FLORATHEEXPLORER_SCREENS_ISCREEN_H

#include <cstdint>

namespace flora {

class InputManager;
class Renderer;

enum class ScreenId : uint8_t {
    Splash = 0,
    MainMenu = 1,
    LearningCategory = 2,
    FlowerLearning = 3,
    FruitLearning = 4,
    PlayMenu = 5,
    StageSelection = 6,
    MissionIntro = 7,
    Gameplay = 8,
    StageSuccess = 9,
    GameFailed = 10,
    FinalVictory = 11,
    Settings = 12,
    Count = 13
};

class IScreen {
public:
    virtual ~IScreen() = default;

    virtual void onEnter() {}
    virtual void onExit() {}

    virtual void handleInput(const InputManager& input) = 0;
    virtual void update(float dt) = 0;
    virtual void render(Renderer& renderer) = 0;

    // Return true if the screen consumed the Android Back button press
    virtual bool onBackPressed() { return false; }
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_ISCREEN_H
