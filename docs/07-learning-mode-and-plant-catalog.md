# 07. Learning Mode & Plant Catalog

This guide explains how all **20 plants** from the research paper (10 Flower Plants + 10 Fruit Plants) are stored in `PlantCatalog` and how `LearningController` powers the interactive spelling flashcards independently from OpenGL rendering.

---

## Step 1: The Central Plant Database (`PlantCatalog`)

All plant data is defined once in `app/src/main/cpp/data/PlantCatalog.h` & `PlantCatalog.cpp`. Both **Learning Mode** and **Gameplay Mode** read from this single source of truth!

```cpp
// app/src/main/cpp/data/PlantCatalog.h
struct PlantInfo {
    int id = 0;                               // 0..9 = Flowers, 10..19 = Fruits
    PlantCategory category = PlantCategory::Flowers;
    const char* key = "";                     // Matches PNG & optional pronunciation WAV name
    const char* displayName = "";             // e.g. "Cherry Blossom"
    const char* pluralName = "";              // e.g. "Cherry Blossoms" (used in missions!)
    const char* spelling = "";                // Uppercase spelling tiles: "CHERRY BLOSSOM"
    const char* speechText = "";              // Spoken aloud when tapping Speaker
    const char* friendlyHint = "";            // Short kid-friendly description on the card
    const char* texturePath = "";             // "images/flowers/cherry_blossom.png"
    Color accentColor = Color::Gold();        // Letter tile & sparkle color
};
```

### Example entry from `PlantCatalog.cpp`:
```cpp
{
    9, PlantCategory::Flowers, "rose",
    "Rose", "Roses", "ROSE",
    "Rose. R, O, S, E. Rose!",
    "Classic ruby red flower!",
    "images/flowers/rose.png",
    Color::fromRGBA8(216, 36, 58)
}
```

### How other classes look up plants:
```cpp
// Look up by global ID (0..19)
const PlantInfo& info = PlantCatalog::byId(10); // Returns Banana!

// Look up by category + page index (automatically wraps around 0..9!)
const PlantInfo& flower = PlantCatalog::byCategoryIndex(PlantCategory::Flowers, 0); // Sunflower
```

---

## Step 2: Separating Logic (`LearningController`) from Rendering (`PlantLearningScreen`)

Notice a core rule of clean game architecture used throughout Flora the Explorer:
- **`LearningController`** (`learning/LearningController.cpp`) stores **pure game logic & animation timers** (no OpenGL headers at all!).
- **`PlantLearningScreen`** (`screens/PlantLearningScreen.cpp`) simply calls `LearningController` and draws the result!

### How interactive letter-by-letter spelling works:

```cpp
// app/src/main/cpp/learning/LearningController.cpp
char LearningController::tapLetter(size_t letterIdx) {
    const char* spelling = currentPlant().spelling;
    size_t len = std::strlen(spelling);
    if (letterIdx >= len || letterIdx >= kMaxLetters) return '\0';

    char ch = spelling[letterIdx];
    if (ch == ' ' || ch == '-') return '\0'; // Skip spaces and hyphens

    letterTimers_[letterIdx] = 0.50f;        // Start 0.50s bounce timer for this tile!
    return ch;
}

float LearningController::letterJumpOffset(size_t letterIdx) const {
    if (letterIdx >= kMaxLetters || letterTimers_[letterIdx] <= 0.0f) return 0.0f;
    float norm = letterTimers_[letterIdx] / 0.55f;
    // Moves the tapped letter upward by up to 18px in a smooth parabolic arc
    return -18.0f * std::sin(std::min(1.0f, norm) * 3.1415926f);
}
```

### How the "Speaker" button animates every letter in sequence:
When the child taps the blue Speaker button (`speakBtn_`), `controller_.triggerSpellOut()` sets `spellingOut_ = true`. Every `0.24` seconds inside `LearningController::update(dt)`, `spellCursor_` steps to the next letter and triggers `letterTimers_[spellCursor_] = 0.55f`, creating a playful wave across the word `"R - O - S - E"` while Android TTS reads it aloud!

---

## Step 3: Reusing One Screen Class for Two Categories

In `GameEngine::registerScreens()`, we register **two instances** of `PlantLearningScreen`—one for Flowers and one for Fruits:

```cpp
screens_.registerScreen(
        ScreenId::FlowerLearning,
        std::make_unique<PlantLearningScreen>(*this, PlantCategory::Flowers));
screens_.registerScreen(
        ScreenId::FruitLearning,
        std::make_unique<PlantLearningScreen>(*this, PlantCategory::Fruits));
```

This avoids duplicating 250 lines of flashcard UI code while keeping `FlowerLearning` (Screen 4) and `FruitLearning` (Screen 5) as two distinct screens!

---

**Previous:** [06. Audio: Background Music, Sound Effects & Pronunciation](06-audio-music-sfx-and-pronunciation.md) | **Next:** [08. Gameplay Loop, Fisher-Yates Shuffle & Missions](08-gameplay-randomization-and-missions.md)
