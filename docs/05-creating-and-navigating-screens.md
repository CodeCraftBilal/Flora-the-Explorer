# 05. How to Create a New Screen & Navigate Between Screens

Every page in Flora the Explorer (Splash, Main Menu, Learning, Stage Select, Gameplay, Settings, etc.) implements one simple C++ interface: `IScreen`. This guide walks you step by step through how screens work and how to create a new one from scratch.

---

## Step 1: Understanding the `IScreen` Interface

Look at `app/src/main/cpp/screens/IScreen.h`:

```cpp
class IScreen {
public:
    virtual ~IScreen() = default;

    virtual void onEnter() {}                             // Runs once when screen becomes active
    virtual void onExit() {}                              // Runs once when leaving this screen
    virtual void handleInput(const InputManager& input) = 0; // Check button taps & gestures
    virtual void update(float dt) = 0;                    // Advance timers & animations
    virtual void render(Renderer& renderer) = 0;          // Draw background, sprites, UI, text
    virtual bool onBackPressed() { return false; }        // Handle Android Back button/gesture
};
```

### How `ScreenManager` Switches Screens Smoothly:
When you call:
```cpp
engine_.screens().transitionTo(ScreenId::Settings);
```
Here is what `ScreenManager` (`app/src/main/cpp/screens/ScreenManager.cpp`) does automatically:
1. Blocks stray touch inputs while transitioning (so fast-tapping children cannot double-trigger buttons!).
2. Fades a dark green veil from `alpha = 0.0 -> 1.0` over `0.14` seconds.
3. Calls `oldScreen->onExit()`, switches `currentId_` to `ScreenId::Settings`, and calls `newScreen->onEnter()`.
4. Fades the veil back from `alpha = 1.0 -> 0.0` over `0.14` seconds.

---

## Step 2: Complete Tutorial — Adding a Brand-New Screen (5 Steps)

Suppose you want to add a new **Credits Screen** (`ScreenId::Credits`). Follow these exact 5 steps:

### Step 2.1: Add an ID to `ScreenId` in `screens/IScreen.h`
```cpp
// app/src/main/cpp/screens/IScreen.h
enum class ScreenId : uint8_t {
    Splash = 0,
    // ... existing screens ...
    Settings = 12,
    Credits = 13,  // <-- 1. Add your new screen ID
    Count = 14     // <-- 2. Increment Count!
};
```

### Step 2.2: Create the Header `screens/CreditsScreen.h`
```cpp
#ifndef FLORATHEEXPLORER_SCREENS_CREDITSSCREEN_H
#define FLORATHEEXPLORER_SCREENS_CREDITSSCREEN_H

#include "screens/IScreen.h"
#include "ui/UIComponents.h"

namespace flora {

class GameEngine;

class CreditsScreen : public IScreen {
public:
    explicit CreditsScreen(GameEngine& engine);

    void onEnter() override;
    void handleInput(const InputManager& input) override;
    void update(float dt) override;
    void render(Renderer& renderer) override;
    bool onBackPressed() override;

private:
    GameEngine& engine_;
    CartoonButton backBtn_;
    float elapsed_ = 0.0f;
};

} // namespace flora
#endif
```

### Step 2.3: Create the Implementation `screens/CreditsScreen.cpp`
```cpp
#include "screens/CreditsScreen.h"
#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

CreditsScreen::CreditsScreen(GameEngine& engine) : engine_(engine) {
    backBtn_.configure(
            Rect::fromCenter(86.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_back.png");
}

void CreditsScreen::onEnter() {
    elapsed_ = 0.0f; // Always reset timers when entering the screen!
}

void CreditsScreen::handleInput(const InputManager& input) {
    if (backBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::MainMenu);
    }
}

void CreditsScreen::update(float dt) {
    elapsed_ += dt;
    backBtn_.update(dt);
}

void CreditsScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    // Draw back-to-front (painter's algorithm): Background -> Ambient -> UI -> Text
    if (auto bg = assets.getTexture("images/backgrounds/bg_stage_sky.png")) {
        renderer.drawBackground(*bg);
    }
    ui::drawAmbientGardenElements(renderer, assets, elapsed_);
    ui::drawWoodHeader(renderer, assets, 640.0f, 80.0f, 440.0f, 96.0f, "CREDITS", 40.0f);

    if (auto card = assets.getTexture("images/ui/floral_card.png")) {
        renderer.drawSprite(*card, 640.0f, 390.0f, 680.0f, 420.0f);
    }

    assets.font().drawText(renderer, "Flora the Explorer", 640.0f, 330.0f, 42.0f, Color::LeafGreen());
    assets.font().drawText(renderer, "Built in Native C++17", 640.0f, 410.0f, 30.0f, Color::WarmOrange());

    backBtn_.render(renderer, assets);
}

bool CreditsScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::MainMenu);
    return true;
}

} // namespace flora
```

### Step 2.4: Register It in `core/GameEngine.cpp`
```cpp
#include "screens/CreditsScreen.h"

void GameEngine::registerScreens() {
    // ... existing screens ...
    screens_.registerScreen(ScreenId::Credits, std::make_unique<CreditsScreen>(*this));
}
```

### Step 2.5: Add the `.cpp` File to `app/src/main/cpp/CMakeLists.txt`
```cmake
add_library(floratheexplorer SHARED
        # ... existing files ...
        screens/CreditsScreen.cpp)
```
Now any button on any screen can open it via `engine_.screens().transitionTo(ScreenId::Credits);`!

---

## Step 3: How to Build a Confirmation Modal Overlay (Like the Main Menu Quit Modal)

Sometimes you don't need a whole new screen—you want a popup dialog over the current screen (like our Pause overlay in `GameplayScreen` or Quit confirmation modal in `MainMenuScreen.cpp`).

The pattern is super clean:

```cpp
// 1. Track modal visibility with a boolean flag:
bool showExitConfirm_ = false;

// 2. In handleInput(): handle modal FIRST and `return;` early so background buttons are blocked!
if (showExitConfirm_) {
    if (confirmStayBtn_.handleInput(input)) {
        closeExitModal();
        return;
    }
    if (confirmQuitBtn_.handleInput(input)) {
        engine_.requestExit();
        return;
    }
    return; // Blocks touches from reaching Play/Learn/Settings behind the modal!
}

// 3. In render(): draw the screen normally first, then draw the modal LAST (on top):
if (showExitConfirm_) {
    // Full-screen semi-transparent dark backdrop
    renderer.drawRect(renderer.viewLeft(), renderer.viewTop(),
                      renderer.viewWidth(), renderer.viewHeight(), Color::Black(0.62f));
    // Centered floral card + STAY & QUIT buttons
    renderExitConfirmModal(renderer);
}
```

### Key takeaway:
Because OpenGL draws in **painter's order** (later calls appear on top of earlier calls), drawing the dark backdrop and modal card at the very end of `render()` automatically layers it over the entire screen!

---

**Previous:** [04. Touch Input, UI Buttons & Animations](04-touch-input-buttons-and-animations.md) | **Next:** [06. Audio: Background Music, Sound Effects & Pronunciation](06-audio-music-sfx-and-pronunciation.md)
