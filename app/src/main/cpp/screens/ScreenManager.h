#ifndef FLORATHEEXPLORER_SCREENS_SCREENMANAGER_H
#define FLORATHEEXPLORER_SCREENS_SCREENMANAGER_H

#include <array>
#include <memory>

#include "screens/IScreen.h"

namespace flora {

class ScreenManager {
public:
    ScreenManager() = default;
    ~ScreenManager() = default;

    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;

    void registerScreen(ScreenId id, std::unique_ptr<IScreen> screen);
    bool hasScreen(ScreenId id) const;

    void setImmediate(ScreenId id);
    void transitionTo(ScreenId id, float fadeDuration = 0.28f);

    ScreenId currentScreenId() const { return currentId_; }
    bool isTransitioning() const { return fadePhase_ != FadePhase::None; }

    void handleInput(InputManager& input);
    void update(float dt);
    void render(Renderer& renderer);

private:
    enum class FadePhase {
        None,
        FadingOut,
        FadingIn
    };

    IScreen* getScreen(ScreenId id) const;

    std::array<std::unique_ptr<IScreen>, static_cast<size_t>(ScreenId::Count)> screens_{};
    ScreenId currentId_ = ScreenId::Splash;
    ScreenId targetId_ = ScreenId::Splash;
    bool hasActiveScreen_ = false;

    FadePhase fadePhase_ = FadePhase::None;
    float fadeTimer_ = 0.0f;
    float fadeHalfDuration_ = 0.14f;
    float fadeAlpha_ = 0.0f;
};

} // namespace flora

#endif // FLORATHEEXPLORER_SCREENS_SCREENMANAGER_H
