#ifndef FLORATHEEXPLORER_SCREENS_LEARNINGCATEGORYSCREEN_H
#define FLORATHEEXPLORER_SCREENS_LEARNINGCATEGORYSCREEN_H

#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

class LearningCategoryScreen : public IScreen {
public:
    explicit LearningCategoryScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    GameEngine& engine_;

    CartoonButton flowersCardBtn_;
    CartoonButton fruitsCardBtn_;
    CartoonButton backBtn_;
    CartoonButton homeBtn_;

    float elapsed_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_LEARNINGCATEGORYSCREEN_H
