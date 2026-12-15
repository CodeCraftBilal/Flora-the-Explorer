# Flora the Explorer — Beginner Developer Documentation

Welcome! This folder explains **how every part of Flora the Explorer works**, written specifically for entry-level C++ and Android game developers.

Every guide shows **real code blocks** from the project followed by a **step-by-step plain-English explanation** of what each line does and how you can modify or extend it.

---

## Sequential Reading Order

Follow these guides in order from `01` to `09` to understand the entire game from startup to AI agent and local saving:

| # | Guide | What You Will Learn |
| :-: | :--- | :--- |
| **01** | [Project Setup, GameActivity & the Game Loop](01-project-setup-and-game-loop.md) | How Android launches our C++ library (`MainActivity.kt`, `CMakeLists.txt`), `android_main`, the 60 FPS game loop, delta time (`dt`), and pause/resume lifecycle. |
| **02** | [2D Rendering, Shaders & Responsive Coordinates](02-graphics-renderer-and-coordinates.md) | The virtual `1280x720` screen grid, OpenGL ES 3.0 shaders, batched quad drawing, and tinted cartoon `BitmapFont` text. |
| **03** | [How to Import, Load & Draw PNG Images](03-importing-and-using-png-images.md) | Where to place PNGs, how `TextureAsset` decodes them with `zlib`, how `AssetManager` caches them, and how to draw sprites with rotation, scale, and tint. |
| **04** | [Touch Input, UI Buttons & Animations](04-touch-input-buttons-and-animations.md) | Mapping phone touches to virtual coordinates, building `CartoonButton`s, procedural animations (bounce, sway, pop-in), and `ParticleSystem` sparkles & confetti. |
| **05** | [How to Create a New Screen & Navigate Between Screens](05-creating-and-navigating-screens.md) | The `IScreen` interface, `ScreenManager` crossfades, a complete step-by-step recipe to add a brand-new screen, and how to build a confirmation modal. |
| **06** | [Audio: Background Music, Sound Effects & Pronunciation](06-audio-music-sfx-and-pronunciation.md) | How to add `.wav` sound effects, how our native NDK `AAudio` real-time mixer works, and how plant pronunciation uses WAV overrides + Android `TextToSpeech`. |
| **07** | [Learning Mode & Plant Catalog](07-learning-mode-and-plant-catalog.md) | How the 20 flowers and fruits are defined in `PlantCatalog`, how to add a new plant, and how `LearningController` powers interactive letter spelling. |
| **08** | [Gameplay Loop, Fisher-Yates Shuffle & Missions](08-gameplay-randomization-and-missions.md) | How `RandomizationManager` shuffles slots/missions, how `MissionManager` scales Stages 1–10, and how `GameplayController` handles bubbles, timers, and fail-restarts. |
| **09** | [The 7-State Finite State Machine (FSM) & Saving Progress](09-fsm-agent-and-saving-progress.md) | How `FloraAgentFSM` implements States **A–G** with a clean transition table, how `CompanionWidget` animates Flora, and how `ProgressManager` saves data safely. |

---

## Quick "How Do I...?" Cheat Sheet

- **Add a new `.png` image and show it on screen?** $\to$ [Guide 03](03-importing-and-using-png-images.md)
- **Add a clickable button or floating/bouncing animation?** $\to$ [Guide 04](04-touch-input-buttons-and-animations.md)
- **Create a brand-new screen or popup modal?** $\to$ [Guide 05](05-creating-and-navigating-screens.md)
- **Add a new sound effect or custom voiceover audio?** $\to$ [Guide 06](06-audio-music-sfx-and-pronunciation.md)
- **Add or edit a flower or fruit in Learning Mode?** $\to$ [Guide 07](07-learning-mode-and-plant-catalog.md)
- **Change stage difficulty (timer, target count, bubble speed)?** $\to$ [Guide 08](08-gameplay-randomization-and-missions.md)
- **Edit Flora's 7 FSM states, messages, or expressions?** $\to$ [Guide 09](09-fsm-agent-and-saving-progress.md)

---

## Big-Picture Architecture Diagram

```mermaid
flowchart LR
    MA["MainActivity.kt<br/>(Android Host + TTS)"] --> MAIN["main.cpp<br/>(android_main)"]
    MAIN --> ENG["GameEngine<br/>(Main Loop & Lifecycle)"]
    ENG --> REN["Renderer + BitmapFont<br/>(OpenGL ES 3.0)"]
    ENG --> AST["AssetManager<br/>(PNG & File Cache)"]
    ENG --> AUD["AudioManager<br/>(NDK AAudio Mixer)"]
    ENG --> INP["InputManager<br/>(Touch & Back Key)"]
    ENG --> STO["ProgressManager<br/>(Save / Load)"]
    ENG --> SCR["ScreenManager<br/>(13 Game Screens)"]
    SCR --> LRN["LearningController + PlantCatalog"]
    SCR --> GP["GameplayController + MissionManager + RandomizationManager"]
    SCR --> FSM["FloraAgentFSM (7 States A-G) + CompanionWidget"]
```

Ready to start? Jump into **[Guide 01: Project Setup, GameActivity & the Game Loop](01-project-setup-and-game-loop.md)**!
