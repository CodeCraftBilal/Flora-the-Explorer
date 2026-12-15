#ifndef FLORATHEEXPLORER_SCREENS_SETTINGSSCREEN_H
#define FLORATHEEXPLORER_SCREENS_SETTINGSSCREEN_H

#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

// Screen 13: Child-friendly Settings Screen (Music, SFX, Voice, Reset Progress)
class SettingsScreen : public IScreen {
public:
    explicit SettingsScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    void syncToggleVisuals();

    GameEngine& engine_;

    CartoonButton backBtn_;
    CartoonButton homeBtn_;
    CartoonButton musicToggleBtn_;
    CartoonButton sfxToggleBtn_;
    CartoonButton voiceToggleBtn_;
    CartoonButton resetProgressBtn_;

    float elapsed_ = 0.0f;
    bool confirmResetArmed_ = false;
    float confirmTimer_ = 0.0f;
    float feedbackTimer_ = 0.0f;
    const char* feedbackLine_ = "Tap any button!";
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_SETTINGSSCREEN_H
