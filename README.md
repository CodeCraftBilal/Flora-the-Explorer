# Flora the Explorer — Native C++ Android Educational Game

An Android 2D educational adventure game for children aged **3–6 years**, built with **C++17**, **Android Native GameActivity**, **OpenGL ES 3.0**, and **Android NDK AAudio**.

Based on the research paper:
> A. F. Pukeng, R. R. Fauzi, Lilyana, R. Andrea, E. Yulsilviana, and S. Mallala, *"An intelligent agent of finite state machine in educational game 'Flora the Explorer'"*, Journal of Physics: Conference Series **1341** (2019) 042006.

---

## Key Features

- **100% Native C++17 Game Engine**: Modular architecture (`GameEngine`, batched GLES 3.0 `Renderer`, `BitmapFont`, `ParticleSystem`, `AssetManager`, `InputManager`, `ScreenManager`, `AudioManager`, `ProgressManager`) hosted via `androidx.games:games-activity:4.0.0`.
- **Two Interactive Learning Categories (20 Species)**:
  - **Flower Plants (10)**: Sunflower, Camellia, Crocus, Tangan-tangan, Cherry Blossom, Tulips, Lily, Jasmine, Orchid, Rose.
  - **Fruit Plants (10)**: Banana, Orange, Apple, Grapes, Cherry, Avocado, Pineapple, Strawberry, Lemon, Watermelon.
  - Each flashcard displays a large illustration, kid-friendly hint, tappable letter-by-letter spelling tiles, pronunciation audio, and previous/next/star navigation.
- **10 Progressive Gameplay Stages with Fisher-Yates Randomization**:
  - Randomized collection missions scaling from 2 to 6 target items and 30s to 24s timers across Stages 1–10.
  - Bubble-wrapped plants spawn across 11 shuffled non-overlapping slots with alternating wave lifetimes so positions can never be memorized.
  - Completing a stage awards **1 gold star** and unlocks the next stage; failing a stage displays stars acquired and restarts the campaign at **Stage 1** (matching the original paper). Completing Stage 10 awards the **10-Star Final Victory** screen.
- **7-State Finite State Machine (FSM) Intelligent Companion Agent**:
  - Implemented as a pure, rendering-independent table-driven DFSM (`FloraAgentFSM`) covering all 7 states from Figure 4 of the research paper:
    - **A. `Standby`** — Idle waiting pose (`flora_standby.png`).
    - **B. `True`** — Immediate positive acknowledgment on correct tap (`flora_true.png`).
    - **C. `Happy`** — Joyful follow-up celebration & streak feedback (`flora_happy.png`).
    - **D. `Wrong`** — Gentle surprised expression on first incorrect tap (`flora_wrong.png`).
    - **E. `Upset`** — Annoyed wiggle on repeated incorrect taps (`flora_upset.png`).
    - **F. `Lost`** — Sad crying expression when time expires (`flora_lost.png`).
    - **G. `Wins`** — Ecstatic cheering jump when completing a stage or all 10 stages (`flora_wins.png`).
- **Native Audio & Local Persistence**:
  - Real-time low-latency **NDK AAudio** mixer for looping garden background music and 9 polyphonic WAV sound effects, plus spoken English plant pronunciation via Android `TextToSpeech` (with drop-in `.wav` override support).
  - Crash-safe atomic local persistence (`flora_progress.dat` in `internalDataPath`) saving unlocked stages, earned stars, and audio preferences across app restarts.
- **All 13 Screens**:
  1. Splash Screen
  2. Main Menu
  3. Learning Category Selection
  4. Flower Plants Learning
  5. Fruit Plants Learning
  6. Play Menu (Start / Continue / Select Stage)
  7. Stage Selection (10-stage grid with padlocks & gold stars)
  8. Mission Introduction (cloud banner)
  9. Active Gameplay (HUD, timer, Pause overlay, bubbles, 7-state FSM agent)
  10. Successful Stage Screen (+1 Star)
  11. Failed Game Screen (Restart from Stage 1)
  12. Final Victory Screen (10 Stars!)
  13. Settings Screen (Music, SFX, Voice toggles & two-step Reset Progress)

---

## Project Structure

```text
app/src/main/
├── AndroidManifest.xml                  # Fullscreen sensorLandscape GameActivity
├── java/com/example/floratheexplorer/
│   └── MainActivity.kt                  # Thin GameActivity host + immersive bars + TTS/exit JNI bridge
├── assets/
│   ├── images/
│   │   ├── backgrounds/                 # 5 cartoon garden/farm/tree scenes (1280x720)
│   │   ├── characters/                  # 7 Flora FSM expression sprites (A–G)
│   │   ├── flowers/                     # 10 flower plant illustrations
│   │   ├── fruits/                      # 10 fruit plant illustrations
│   │   └── ui/                          # Buttons, cards, banners, bubble orb, stars, icons, cartoon font atlas
│   └── audio/
│       ├── music/garden_melody.wav      # Looping background melody
│       ├── effects/*.wav                # 9 gameplay & UI sound effects
│       └── pronunciation/               # Optional <plant_key>.wav overrides (auto-falls back to Android TTS)
└── cpp/
    ├── CMakeLists.txt                   # C++17 build linking game-activity, GLESv3, EGL, aaudio, z
    ├── main.cpp                         # android_main loop & lifecycle dispatch
    ├── core/                            # GameEngine, GameStateManager
    ├── graphics/                        # Renderer, Shader, TextureAsset (zlib PNG), BitmapFont, ParticleSystem
    ├── assets/                          # AssetManager (GL texture cache & context reload)
    ├── audio/                           # AudioManager (NDK AAudio real-time mixer + pronunciation)
    ├── storage/                         # ProgressManager (atomic local save/load)
    ├── input/                           # InputManager (screen-to-1280x720 virtual touch & Back key)
    ├── data/                            # PlantCatalog (20 canonical plants)
    ├── agent/                           # FloraAgentFSM (pure 7-state DFSM) & CompanionWidget (visual presenter)
    ├── learning/                        # LearningController (paging & interactive letter spelling)
    ├── gameplay/                        # RandomizationManager, MissionManager, GameplayController
    ├── ui/                              # CartoonButton & shared garden UI helpers
    └── screens/                         # ScreenManager + all 13 IScreen implementations
```

---

## Requirements & Build Instructions

### Prerequisites
- **Android Studio** (with **NDK** and **CMake 3.22.1** installed via SDK Manager)
- **Android Device or Emulator** running **Android 9.0 (API 28)** or higher (`targetSdk = 37`)

### Build & Run from Android Studio
1. Open the project folder `FloratheExplorer` in Android Studio.
2. Wait for Gradle & CMake sync to finish.
3. Connect an Android device (USB debugging enabled) or launch an AVD.
4. Click **Run (`app`)**.

### Build from Command Line
```powershell
.\gradlew.bat :app:assembleDebug
```
The built APK is output to `app/build/outputs/apk/debug/app-debug.apk`.

---

## How to Play

1. **Learn Mode**: From the Main Menu, tap the **Book (LEARN)** sunflower button, pick **Flower Plants** or **Fruit Plants**, browse all 10 plants with the left/right arrows or star dots, tap the plant or **Speaker** button to hear pronunciation, and tap individual spelling letters to practice spelling.
2. **Play Mode**: Tap the **Play** sunflower button to start a new campaign from Stage 1, continue your saved stage, or pick an unlocked stage from the 10-stage board.
3. **Complete Missions**: Read/view the cloud mission prompt (e.g., *"Collect 3 Bananas"*), tap **START!**, and pop matching bubbles before the countdown timer reaches zero. Watch **Flora** react in real time across all 7 FSM states!
4. **Settings**: Tap the gear icon on the Main Menu to toggle **Background Music**, **Sound Effects**, or **Voice Reading**, or to safely reset saved progress.

---

## Beginner Developer Documentation

Looking for a step-by-step walkthrough of the C++ codebase (how the game loop works, how to import PNGs, how to add audio/animations, how to create a new screen, and how the 7-state FSM works)?

Start with the sequential beginner guides in [`docs/README.md`](docs/README.md)!

---

## Custom Asset Notes

- All cartoon illustrations, backgrounds, UI elements, bitmap font atlas, and WAV audio effects included in `app/src/main/assets/` are original project assets.
- For custom recorded voiceovers in Learning Mode, drop 16-bit 22050Hz mono PCM `.wav` files into `app/src/main/assets/audio/pronunciation/` named after each plant key (e.g. `sunflower.wav`, `rose.wav`, `banana.wav`, `watermelon.wav` — see `assets/audio/pronunciation/README.txt`). When omitted, Android's built-in English `TextToSpeech` pronounces all 20 plants automatically.
