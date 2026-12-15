# 06. Audio: Background Music, Sound Effects & Pronunciation

Flora the Explorer plays looping garden music, crisp sound effects, and spoken plant names—all managed through `AudioManager` (`app/src/main/cpp/audio/AudioManager.h` & `.cpp`) using Android NDK's native **AAudio** API (no external audio libraries required).

---

## Step 1: Where Audio Files Live

```text
app/src/main/assets/audio/
├── music/
│   └── garden_melody.wav       # Looping background melody (16-bit 22050Hz mono PCM WAV)
├── effects/
│   ├── btn_tap.wav             # Soft UI button click
│   ├── bubble_pop.wav          # Bubble pop sound
│   ├── collect_correct.wav     # FSM State B (True) chime
│   ├── collect_happy.wav       # FSM State C (Happy) sparkle arpeggio
│   ├── tap_wrong.wav           # FSM State D (Wrong) gentle boing
│   ├── agent_upset.wav         # FSM State E (Upset) low wobble
│   ├── stage_win.wav           # FSM State G (Wins) stage fanfare
│   ├── game_victory.wav        # 10-star finale fanfare
│   └── mission_fail.wav        # FSM State F (Lost) gentle downward cadence
└── pronunciation/
    └── README.txt              # Drop optional <plant_key>.wav voice recordings here!
```

---

## Step 2: Playing a Sound Effect from Anywhere in C++

Playing any sound effect takes **one line** of code:

```cpp
engine_.audio().playEffect(SoundEffect::ButtonTap);
engine_.audio().playEffect(SoundEffect::BubblePop);
engine_.audio().playEffect(SoundEffect::StageWin);
```

- If the player muted Sound Effects in the **Settings Screen**, `playEffect()` automatically does nothing!
- Up to **8 sound effects** can overlap smoothly at the same time (polyphonic mixing), so tapping bubbles rapidly never cuts off previous pops or chimes.

---

## Step 3: How to Add a Brand-New Sound Effect (3 Steps)

Suppose you want to add `star_sparkle.wav`:

1. Place your **16-bit 22050Hz mono PCM `.wav`** file at:
   `app/src/main/assets/audio/effects/star_sparkle.wav`
2. Add an enum entry in `app/src/main/cpp/audio/AudioManager.h` (before `Count`):
   ```cpp
   enum class SoundEffect : uint8_t {
       ButtonTap = 0,
       // ... existing effects ...
       MissionFail,
       StarSparkle, // <-- Add here
       Count
   };
   ```
3. Add its path in the exact same order in `kSfxAssetPaths[]` inside `app/src/main/cpp/audio/AudioManager.cpp`:
   ```cpp
   constexpr const char* kSfxAssetPaths[static_cast<size_t>(SoundEffect::Count)] = {
       "audio/effects/btn_tap.wav",
       // ...
       "audio/effects/mission_fail.wav",
       "audio/effects/star_sparkle.wav" // <-- Matches SoundEffect::StarSparkle!
   };
   ```
`AudioManager::init()` automatically loads and decodes every entry in `kSfxAssetPaths` into memory at startup!

---

## Step 4: How the Native NDK `AAudio` Mixer Works Under the Hood

Android's `AAudio` calls our C++ function `renderAudioFrames()` on a dedicated high-priority audio thread every few milliseconds to ask for the next chunk of sound samples:

```cpp
// app/src/main/cpp/audio/AudioManager.cpp
aaudio_data_callback_result_t AudioManager::renderAudioFrames(float* outBuffer, int32_t numFrames) {
    // 1. Start with silence (all zeros)
    std::memset(outBuffer, 0, static_cast<size_t>(numFrames) * sizeof(float));

    if (paused_.load(std::memory_order_relaxed)) {
        return AAUDIO_CALLBACK_RESULT_CONTINUE;
    }

    // 2. Add looping background music (24% volume so SFX and voice stay clear)
    if (musicEnabled_.load(std::memory_order_relaxed) && !bgmClip_.samples.empty()) {
        const size_t bgmLen = bgmClip_.samples.size();
        for (int32_t i = 0; i < numFrames; ++i) {
            outBuffer[i] += bgmClip_.samples[bgmCursor_] * 0.24f;
            bgmCursor_ = (bgmCursor_ + 1) % bgmLen; // Loops seamlessly!
        }
    }

    // 3. Add all currently playing sound effects (try_lock never stalls the audio thread!)
    if (sfxEnabled_.load(std::memory_order_relaxed) && mixerMutex_.try_lock()) {
        for (auto& v : voices_) {
            if (!v.active || !v.clip) continue;
            for (int32_t i = 0; i < numFrames && v.cursor < v.clip->samples.size(); ++i) {
                outBuffer[i] += v.clip->samples[v.cursor++] * v.gain;
            }
            if (v.cursor >= v.clip->samples.size()) {
                v.active = false; // Sound finished playing; free slot!
            }
        }
        mixerMutex_.unlock();
    }

    // 4. Clamp to [-0.95, +0.95] so overlapping sounds never clip or distort
    for (int32_t i = 0; i < numFrames; ++i) {
        outBuffer[i] = std::clamp(outBuffer[i], -0.95f, 0.95f);
    }
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
```

### Important real-time audio concepts explained:
- **Why `std::atomic<bool>` for mute flags?** Reading a normal `bool` from two threads at once is a data race in C++. `std::atomic<bool>` lets the UI thread toggle `musicEnabled_` safely while the audio thread reads it.
- **Why `try_lock()` instead of `lock()`?** Audio callbacks must finish in ~2 milliseconds or the user hears crackles. `try_lock()` never waits if the main thread happens to be adding a new sound at that exact microsecond.
- **Headphone disconnect safety**: If a child unplugs headphones, `onAudioErrorCallback` catches `AAUDIO_ERROR_DISCONNECTED`, sets `needsReopen_ = true`, and `GameEngine::stepFrame()` safely reopens the audio stream on the new speaker!

---

## Step 5: Plant Pronunciation (Custom WAV + Automatic Android TTS)

To pronounce a plant name or phrase aloud:

```cpp
// Plays "audio/pronunciation/rose.wav" if present; otherwise speaks "Rose. R, O, S, E. Rose!"
engine_.audio().playPronunciation("rose", "Rose. R, O, S, E. Rose!");
```

### How it works:
1. First checks `voiceEnabled_` (controlled in **Settings**).
2. Looks for a custom voiceover file at `assets/audio/pronunciation/<plantKey>.wav` and caches it if found.
3. If no `.wav` exists, it invokes our `speakCallback_`, which calls `MainActivity.speakText(text)` via JNI so Android's built-in English `TextToSpeech` voice speaks it clearly!

---

**Previous:** [05. How to Create a New Screen & Navigate Between Screens](05-creating-and-navigating-screens.md) | **Next:** [07. Learning Mode & Plant Catalog](07-learning-mode-and-plant-catalog.md)
