# 04. Touch Input, UI Buttons & Animations

This guide explains how taps on the phone screen are converted into game actions, how to build reusable cartoon buttons, and how our smooth animations and sparkle particle effects are coded in C++.

---

## Step 1: How Touch Input Works (`InputManager`)

When a child touches the phone screen, Android sends raw physical pixels (e.g. `(1200, 540)` on a `1600x720` display). `InputManager::poll()` (`app/src/main/cpp/input/InputManager.cpp`) automatically converts every touch into our `1280 x 720` virtual coordinates via `renderer.screenToVirtual(px, py)`.

Inside any screen's `handleInput(const InputManager& input)`, you can check simple one-line properties:

```cpp
void MyScreen::handleInput(const InputManager& input) {
    // True ONLY on the single frame the finger first touches the screen
    if (input.justPressed()) {
        Vec2 pos = input.pressPos(); // Already in 1280x720 virtual space!
        engine_.particles().emitBurst(pos.x, pos.y, 18, Color::Gold());
    }

    // True while the finger is currently held down on the screen
    if (input.isPointerDown()) {
        Vec2 current = input.pointerPos();
    }

    // True ONLY on the single frame the finger lifts off the screen
    if (input.justReleased()) {
        Vec2 liftPos = input.releasePos();
    }
}
```

### Why `justPressed()` vs `justReleased()` matters:
- **Gameplay bubbles** use `justPressed()` so popping a moving bubble feels instant and responsive for 3–6 year olds.
- **Menu buttons (`CartoonButton`)** use press-down + release-inside (`justReleased()`) so the child sees the button visually squish down when pressed and can slide their finger off if they change their mind!

---

## Step 2: Creating and Using a `CartoonButton`

`CartoonButton` (`app/src/main/cpp/ui/UIComponents.h`) gives you a ready-made animated button with generous touch padding (`+10px` on every side for small fingers), press-squish animation, and optional pulsing!

### 1. Declare it in your screen header (`.h`):
```cpp
#include "ui/UIComponents.h"

class MyScreen : public IScreen {
private:
    CartoonButton playBtn_;
};
```

### 2. Configure it once in your constructor (`.cpp`):
```cpp
MyScreen::MyScreen(GameEngine& engine) : engine_(engine) {
    playBtn_.configure(
            Rect::fromCenter(640.0f, 450.0f, 320.0f, 110.0f), // centerX, centerY, width, height
            "images/ui/btn_pill_green.png",                   // button background PNG
            "",                                               // optional icon PNG (empty = text only)
            "START!",                                         // centered button text
            38.0f,                                            // font size
            Color::White()                                    // text color
    );
    playBtn_.setPulse(true); // Gentle breathing scale to invite kids to tap!
}
```

### 3. Wire its 3 lifecycle calls (`handleInput`, `update`, `render`):
```cpp
void MyScreen::handleInput(const InputManager& input) {
    if (playBtn_.handleInput(input)) {
        // Button was tapped!
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::Gameplay);
    }
}

void MyScreen::update(float dt) {
    playBtn_.update(dt); // Smoothly animates press squish & breathing pulse
}

void MyScreen::render(Renderer& renderer) {
    playBtn_.render(renderer, engine_.assets());
}
```

---

## Step 3: How Procedural Animations Work in C++

Instead of needing huge video files or 30-frame sprite sheets for every motion, Flora the Explorer uses clean **math-based procedural animations** driven by an `elapsed_` timer (`elapsed_ += dt;`) in `update(dt)`:

### Pattern A: Gentle Floating / Bobbing (Title Logo, Plants, Clouds)
```cpp
// Moves smoothly up and down by +/- 7 pixels using a sine wave
float bobY = std::sin(elapsed_ * 2.5f) * 7.0f;
renderer.drawSprite(*logo, 640.0f, 172.0f + bobY, 600.0f, 200.0f);
```
- `2.5f` controls **speed** (higher = faster).
- `7.0f` controls **distance** in virtual pixels (higher = bigger bob).

### Pattern B: Joyful Bouncing (Flora Cheering)
```cpp
// std::abs(sin(...)) makes a bouncy arc that always jumps UPWARD from the ground!
float jump = std::abs(std::sin(elapsed_ * 6.5f)) * 20.0f;
renderer.drawSprite(*floraTex, 205.0f, 540.0f - jump, 236.0f, 236.0f);
```
- Remember `Y` increases downward, so **subtracting** `jump` moves Flora **upward**!

### Pattern C: Swaying Flowers in the Breeze
```cpp
// Gentle left-right rotation in radians (+/- 0.08 rad ≈ +/- 4.5 degrees)
float swayRad = std::sin(elapsed_ * 2.8f) * 0.08f;
renderer.drawSprite(*sunflowerTex, 380.0f, 520.0f, 150.0f, 150.0f, swayRad);
```

### Pattern D: Smooth Pop-In Easing (Cards, Modals, Bubbles)
```cpp
// p goes from 0.0 to 1.0 over 0.35 seconds
float p = std::clamp(elapsed_ / 0.35f, 0.0f, 1.0f);
// Cubic ease-out: starts fast and settles gently into place
float easeOut = 1.0f - std::pow(1.0f - p, 3.0f);
float scale = 0.85f + 0.15f * easeOut; // Animates 85% -> 100%
renderer.drawSprite(*cardTex, 640.0f, 360.0f, 680.0f * scale, 420.0f * scale);
```

### Pattern E: Looping Drifting Clouds
```cpp
// std::fmod wraps X back to -140 once it drifts past the right edge (1420)
float cloudX = std::fmod(150.0f + elapsed_ * 18.0f, 1560.0f) - 140.0f;
renderer.drawSprite(*cloudTex, cloudX, 95.0f, 210.0f, 105.0f);
```

### Pattern F: Quick Shake on Wrong Tap (Bubbles & Flora `Wrong`/`Upset`)
```cpp
// Fast horizontal wiggle that fades out as wrongShakeTimer approaches 0
float shakeX = std::sin(wrongShakeTimer * 55.0f) * 10.0f;
```

---

## Step 4: Adding Sparkles & Victory Confetti (`ParticleSystem`)

`ParticleSystem` (`app/src/main/cpp/graphics/ParticleSystem.cpp`) uses a fixed-size pool of **160 particles** (`std::array<Particle, 160>`), so emitting sparkles never allocates memory during gameplay. `GameEngine` automatically updates and draws it on top of every screen!

Trigger effects anywhere in one line:

```cpp
// 1. Radial sparkle burst (e.g., when tapping a button or popping a correct bubble)
engine_.particles().emitBurst(
        pos.x,          // center X
        pos.y,          // center Y
        20,             // number of sparkles
        Color::Gold(),  // sparkle color
        250.0f          // max outward speed
);

// 2. Colorful falling confetti across the top of the screen (e.g., Stage Win / Victory)
engine_.particles().emitConfetti(
        140.0f,  // left X bound
        1140.0f, // right X bound
        40.0f,   // starting top Y
        60       // confetti piece count
);
```

---

**Previous:** [03. How to Import, Load & Draw PNG Images](03-importing-and-using-png-images.md) | **Next:** [05. How to Create a New Screen & Navigate Between Screens](05-creating-and-navigating-screens.md)
