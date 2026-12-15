# Flora the Explorer v1.0.0 — Initial Release

**Flora the Explorer** is a colorful, child-friendly 2D Android educational adventure game for ages **3–6**, built natively in **C++17** with **Android GameActivity**, **OpenGL ES 3.0**, and **NDK AAudio**, implementing the research paper *"An intelligent agent of finite state machine in educational game 'Flora the Explorer'"* (Pukeng et al., 2019).

---

## Highlights & Features

- **7-State Finite State Machine (FSM) Companion Agent (`FloraAgentFSM`)**
  - Table-driven deterministic state machine covering all seven states from Figure 4 of the research paper: **A. Standby**, **B. True**, **C. Happy**, **D. Wrong**, **E. Upset**, **F. Lost**, and **G. Wins**.
  - Expressive animations, contextual speech bubbles, and state-triggered sound effects reacting in real time to every player action.
- **Interactive Learning Mode (2 Categories, 20 Plants)**
  - **Flower Plants (10)**: Sunflower, Camellia, Crocus, Tangan-tangan, Cherry Blossom, Tulips, Lily, Jasmine, Orchid, Rose.
  - **Fruit Plants (10)**: Banana, Orange, Apple, Grapes, Cherry, Avocado, Pineapple, Strawberry, Lemon, Watermelon.
  - Tappable letter-by-letter spelling tiles, pronunciation audio (Android `TextToSpeech` + optional custom `.wav` overrides), and star pagination.
- **10 Progressive Gameplay Stages with Fisher-Yates Randomization**
  - Non-repeating randomized missions scaling from 2 to 6 items and 30s to 24s timers across Stages 1–10.
  - Bubble-wrapped fruits and flowers spawn in 11 Fisher-Yates shuffled non-overlapping slots with alternating wave cycles so locations cannot be memorized.
  - Awards 1 gold star per completed stage, restarts from Stage 1 on mission failure (following the paper), and rewards completing Stage 10 with a **10-Star Final Victory** celebration.
- **All 13 Child-Friendly Screens & Polish**
  - Splash, Main Menu (with Quit Confirmation Modal), Learning Categories, Flower & Fruit Learning, Play Menu, 10-Stage Selector, Mission Intro, Active Gameplay (with Pause overlay), Stage Success, Game Failed, Final Victory, and Settings.
  - Native NDK **AAudio** low-latency mixer for looping garden music and 9 polyphonic sound effects.
  - Crash-safe atomic local save/load (`flora_progress.dat`) preserving unlocked stages, stars, and audio preferences.
  - Custom adaptive and mipmap **Flora the Explorer** game launcher icon.
  - Full beginner C++ developer documentation series in [`docs/`](docs/README.md).

---

## Download & Installation

1. Download **`FloraTheExplorer-v1.0.0-signed.apk`** from the Assets section below.
2. Open the APK on any Android **9.0 (API 28)** or higher device (supports `arm64-v8a`, `armeabi-v7a`, `x86`, and `x86_64`).
3. Allow installation from your browser/file manager if prompted, then launch **Flora the Explorer**!

### APK Verification Details
- **Version:** `1.0.0` (`versionCode 1`)
- **Min / Target SDK:** Android 9.0 (API 28) / API 37
- **APK Size:** `10.04 MB` (`10,531,834` bytes)
- **Signing:** APK Signature Scheme v2 (RSA 2048-bit)
- **SHA-256:** `86E56FDA7B0755F8268D1016A056900FEEB8CC3F8DCCBD98CACF9E7E606C0714`
