#include "screens/ScreenManager.h"

#include <algorithm>
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

void ScreenManager::registerScreen(ScreenId id, std::unique_ptr<IScreen> screen) {
    auto idx = static_cast<size_t>(id);
    if (idx < screens_.size()) {
        screens_[idx] = std::move(screen);
    }
}

bool ScreenManager::hasScreen(ScreenId id) const {
    auto idx = static_cast<size_t>(id);
    return idx < screens_.size() && screens_[idx] != nullptr;
}

IScreen* ScreenManager::getScreen(ScreenId id) const {
    auto idx = static_cast<size_t>(id);
    if (idx >= screens_.size()) return nullptr;
    return screens_[idx].get();
}

void ScreenManager::setImmediate(ScreenId id) {
    if (!hasScreen(id)) return;

    if (hasActiveScreen_) {
        if (IScreen* prev = getScreen(currentId_)) {
            prev->onExit();
        }
    }

    currentId_ = id;
    targetId_ = id;
    hasActiveScreen_ = true;
    fadePhase_ = FadePhase::None;
    fadeAlpha_ = 0.0f;

    if (IScreen* next = getScreen(currentId_)) {
        next->onEnter();
    }
}

void ScreenManager::transitionTo(ScreenId id, float fadeDuration) {
    if (!hasScreen(id)) return;
    if (!hasActiveScreen_) {
        setImmediate(id);
        return;
    }
    if (fadePhase_ == FadePhase::FadingOut && targetId_ == id) {
        return;
    }

    targetId_ = id;
    fadeHalfDuration_ = std::max(0.05f, fadeDuration * 0.5f);
    fadeTimer_ = 0.0f;
    fadePhase_ = FadePhase::FadingOut;
}

void ScreenManager::handleInput(InputManager& input) {
    if (!hasActiveScreen_ || fadePhase_ != FadePhase::None) {
        input.consumeBackPressed();
        return;
    }

    IScreen* active = getScreen(currentId_);
    if (!active) return;

    if (input.consumeBackPressed()) {
        active->onBackPressed();
        return;
    }
    active->handleInput(input);
}

void ScreenManager::update(float dt) {
    if (hasActiveScreen_) {
        if (IScreen* active = getScreen(currentId_)) {
            active->update(dt);
        }
    }

    if (fadePhase_ == FadePhase::FadingOut) {
        fadeTimer_ += dt;
        fadeAlpha_ = std::min(1.0f, fadeTimer_ / fadeHalfDuration_);
        if (fadeTimer_ >= fadeHalfDuration_) {
            if (IScreen* prev = getScreen(currentId_)) {
                prev->onExit();
            }
            currentId_ = targetId_;
            if (IScreen* next = getScreen(currentId_)) {
                next->onEnter();
            }
            fadePhase_ = FadePhase::FadingIn;
            fadeTimer_ = 0.0f;
        }
    } else if (fadePhase_ == FadePhase::FadingIn) {
        fadeTimer_ += dt;
        fadeAlpha_ = 1.0f - std::min(1.0f, fadeTimer_ / fadeHalfDuration_);
        if (fadeTimer_ >= fadeHalfDuration_) {
            fadePhase_ = FadePhase::None;
            fadeAlpha_ = 0.0f;
        }
    }
}

void ScreenManager::render(Renderer& renderer) {
    if (hasActiveScreen_) {
        if (IScreen* active = getScreen(currentId_)) {
            active->render(renderer);
        }
    }

    if (fadePhase_ != FadePhase::None && fadeAlpha_ > 0.001f) {
        renderer.drawRect(
                renderer.viewLeft(),
                renderer.viewTop(),
                renderer.viewWidth(),
                renderer.viewHeight(),
                Color::fromRGBA8(22, 42, 24, fadeAlpha_));
    }
}

} // namespace flora
