# 01. Project Setup, GameActivity & the Game Loop

This guide explains how Android starts our C++ game, how CMake compiles our source files into a native library, and how the game runs smoothly frame by frame.

---

## Step 1: How Android Launches Our C++ Code

Even in a C++ Android game, Android still needs a tiny Kotlin Activity (`MainActivity.kt`) as the entry door. We inherit from `GameActivity`, which bridges Android's screen and touch events to C++.

```kotlin
// app/src/main/java/com/example/floratheexplorer/MainActivity.kt
class MainActivity : GameActivity(), TextToSpeech.OnInitListener {
    companion object {
        init {
            System.loadLibrary("floratheexplorer")
        }
    }
```

### Line-by-line explanation:
1. `class MainActivity : GameActivity()` — Tells Android this screen is a native C++ game window instead of a normal XML/Compose UI screen.
2. `System.loadLibrary("floratheexplorer")` — Loads our compiled C++ shared library (`libfloratheexplorer.so`) into memory as soon as the app starts.
3. The rest of `MainActivity.kt` stays minimal: it hides the system status/navigation bars (`hideSystemUi()`), keeps the screen awake (`FLAG_KEEP_SCREEN_ON`), and exposes two small helper methods (`speakText()` and `exitGame()`) that C++ can call when needed.

---

## Step 2: How CMake Builds Our C++ Files

Every time you add a new `.cpp` file to the project, you **must** list it in `app/src/main/cpp/CMakeLists.txt` so the NDK C++ compiler includes it in `libfloratheexplorer.so`.

```cmake
# app/src/main/cpp/CMakeLists.txt
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(floratheexplorer SHARED
        main.cpp
        AndroidOut.cpp
        core/GameEngine.cpp
        # ... all other .cpp files ...
        screens/SettingsScreen.cpp)

target_include_directories(floratheexplorer PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(floratheexplorer
        game-activity::game-activity_static
        EGL
        GLESv3
        aaudio
        z
        jnigraphics
        android
        log)
```

### What each section does:
- `CMAKE_CXX_STANDARD 17` — Enables modern C++17 features (`std::clamp`, `std::string_view`, `constexpr`).
- `add_library(floratheexplorer SHARED ...)` — Compiles all listed `.cpp` files into `libfloratheexplorer.so`.
- `target_include_directories(... ${CMAKE_CURRENT_SOURCE_DIR})` — Lets you write clean `#include "graphics/Renderer.h"` paths from anywhere in `cpp/`.
- `target_link_libraries(...)` — Links built-in Android NDK system libraries (zero third-party bloat):
  - `EGL` & `GLESv3`: OpenGL ES 3.0 2D graphics.
  - `aaudio`: Low-latency C++ audio playback.
  - `z`: `zlib` compression library used to decode `.png` images.
  - `android` & `log`: Asset manager, window APIs, and Logcat debugging.

---

## Step 3: `android_main()` — The Native Entry Point

In a normal desktop C++ program, execution starts at `int main()`. On Android `GameActivity`, execution starts at `android_main(struct android_app* pApp)` in `app/src/main/cpp/main.cpp`:

```cpp
// app/src/main/cpp/main.cpp
void android_main(struct android_app* pApp) {
    flora::GameEngine engine(pApp);
    pApp->userData = &engine;
    pApp->onAppCmd = handle_cmd;

    android_app_set_motion_event_filter(pApp, motion_event_filter_func);

    while (!pApp->destroyRequested) {
        // 1. Poll all pending Android OS lifecycle events (non-blocking)
        bool done = false;
        while (!done) {
            int events = 0;
            android_poll_source* pSource = nullptr;
            int result = ALooper_pollOnce(0, nullptr, &events,
                                          reinterpret_cast<void**>(&pSource));
            switch (result) {
                case ALOOPER_POLL_TIMEOUT:
                case ALOOPER_POLL_WAKE:
                    done = true;
                    break;
                default:
                    if (pSource) pSource->process(pApp, pSource);
                    break;
            }
        }

        // 2. Run one frame of our game!
        if (!pApp->destroyRequested) {
            engine.stepFrame();
        }
    }

    pApp->userData = nullptr;
}
```

### Why this structure is important:
1. **`flora::GameEngine engine(pApp)` lives outside the window lifecycle**: Even if the player presses the Home button (which destroys the OpenGL window surface), `engine` stays alive in memory so the player does **not** lose their current screen or gameplay state!
2. **`ALooper_pollOnce(0, ...)`**: The `0` timeout means *"check if Android sent any OS events (like pause, resume, or window created), and if not, return immediately so we can draw the next game frame."*
3. **`engine.stepFrame()`**: Runs ~60 times per second (once per screen refresh).

---

## Step 4: Handling Android Lifecycle Events

Android tells our game when the screen appears, disappears, or goes to the background via `GameEngine::handleAppCommand(int32_t cmd)`:

```cpp
// app/src/main/cpp/core/GameEngine.cpp
void GameEngine::handleAppCommand(int32_t cmd) {
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app_ && app_->window && renderer_.initSurface(app_->window)) {
                assets_.onGlContextCreated();
                hasWindow_ = true;
                clockInitialized_ = false;
            }
            break;

        case APP_CMD_TERM_WINDOW:
            hasWindow_ = false;
            assets_.onGlContextDestroyed();
            renderer_.destroySurface();
            break;

        case APP_CMD_PAUSE:
        case APP_CMD_STOP:
            isResumed_ = false;
            input_.resetState();
            audio_.pause();
            saveProgress();
            if (screens_.currentScreenId() == ScreenId::Gameplay) {
                state_.setGameplayPaused(true);
            }
            break;
    }
}
```

### Step-by-step breakdown:
- **`APP_CMD_INIT_WINDOW`**: The phone screen is ready to draw on. We initialize OpenGL (`renderer_.initSurface`) and load/reload GPU textures (`assets_.onGlContextCreated`).
- **`APP_CMD_TERM_WINDOW`**: The screen is going away (user switched apps). We release OpenGL textures and destroy the EGL surface cleanly so there are **no memory leaks**.
- **`APP_CMD_PAUSE` / `APP_CMD_STOP`**: We pause background music (`audio_.pause()`), auto-save progress (`saveProgress()`), and auto-pause active gameplay so the timer doesn't run out while the child answers a call or switches apps!

---

## Step 5: One Frame (`stepFrame`) & Delta Time (`dt`)

Every single frame runs four clean steps in `GameEngine::stepFrame()`:

```cpp
// app/src/main/cpp/core/GameEngine.cpp
void GameEngine::stepFrame() {
    input_.poll(app_, renderer_);
    audio_.update();

    const bool active = hasWindow_ && hasFocus_ && isResumed_ && renderer_.isReady();
    if (!active) {
        clockInitialized_ = false;
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
        return;
    }

    auto now = std::chrono::steady_clock::now();
    float dt = 1.0f / 60.0f;
    if (clockInitialized_) {
        std::chrono::duration<float> elapsed = now - lastFrameTime_;
        dt = std::clamp(elapsed.count(), 0.0001f, 0.05f);
    } else {
        clockInitialized_ = true;
    }
    lastFrameTime_ = now;

    // 1. Handle touches & Back key
    screens_.handleInput(input_);
    // 2. Update timers, animations, FSM, and bubbles
    screens_.update(dt);
    particles_.update(dt);
    // 3. Render everything to the screen
    if (renderer_.beginFrame()) {
        screens_.render(renderer_);
        if (auto sparkle = assets_.getTexture("images/ui/particle_sparkle.png")) {
            particles_.render(renderer_, *sparkle);
        }
        renderer_.endFrame();
    }
}
```

### What is `dt` (Delta Time)?
- `dt` is the number of seconds since the previous frame (about `0.0167` seconds at 60 FPS).
- Whenever we move a cloud (`x += 20.0f * dt`) or count down a timer (`remainingTime -= dt`), multiplying by `dt` guarantees the game runs at the **exact same real-world speed** on a 60Hz phone, a 90Hz phone, or a 120Hz tablet!
- We clamp `dt` to at most `0.05f` (1/20th of a second) so if the OS hiccups for half a second, bubbles don't teleport across the screen.

---

**Next:** [02. 2D Rendering, Shaders & Responsive Coordinates](02-graphics-renderer-and-coordinates.md) | [Back to Index](README.md)
