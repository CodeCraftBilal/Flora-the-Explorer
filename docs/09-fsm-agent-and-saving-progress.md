# 09. The 7-State Finite State Machine (FSM) & Saving Progress

This final guide explains the two crowning engineering pieces of Flora the Explorer:
1. The formal **7-State Finite State Machine** (`FloraAgentFSM`) controlling our companion character.
2. **Crash-safe local progress persistence** (`ProgressManager`) and how `SettingsScreen` works.

---

## Part 1: The 7-State Finite State Machine (`FloraAgentFSM`)

In Theory of Automata, a **Deterministic Finite State Machine (DFSM)** is defined by:
- A finite set of states $Q = \{A, B, C, D, E, F, G\}$
- An input alphabet of events $\Sigma$
- A deterministic transition function $\delta: Q \times \Sigma \to Q$
- An initial state $q_0 = A$ (`Standby`)

### Step 1.1: States & Events (`agent/FloraAgentFSM.h`)
```cpp
enum class AgentState : uint8_t {
    Standby = 0, // A: Waiting / idle
    True    = 1, // B: Immediate correct answer confirmation
    Happy   = 2, // C: Joyful celebration feedback
    Wrong   = 3, // D: First wrong tap surprise
    Upset   = 4, // E: Repeated wrong tap annoyed expression
    Lost    = 5, // F: Mission failed (time expired)
    Wins    = 6  // G: Mission or full game won
};

enum class AgentEvent : uint8_t {
    Reset = 0,
    CorrectAnswer,
    FeedbackStep,        // Auto-fired when True (B) finishes -> transitions to Happy (C)
    WrongAnswer,
    RepeatedWrongAnswer, // Consecutive wrong taps >= 2
    FeedbackTimeout,     // Auto-fired when temporary states finish -> returns to Standby (A)
    MissionFailed,
    MissionComplete
};
```

### Step 1.2: The Explicit Transition Table (`agent/FloraAgentFSM.cpp`)
Instead of writing messy nested `if/else` chains scattered across gameplay code, every valid state transition lives in **one clean table**:

```cpp
// app/src/main/cpp/agent/FloraAgentFSM.cpp
constexpr TransitionRule kTransitionTable[] = {
    // From State A (Standby)
    {AgentState::Standby, AgentEvent::CorrectAnswer,       AgentState::True},
    {AgentState::Standby, AgentEvent::WrongAnswer,         AgentState::Wrong},
    {AgentState::Standby, AgentEvent::RepeatedWrongAnswer, AgentState::Upset},
    {AgentState::Standby, AgentEvent::MissionFailed,       AgentState::Lost},
    {AgentState::Standby, AgentEvent::MissionComplete,     AgentState::Wins},

    // From State B (True) -> chains to State C (Happy)!
    {AgentState::True,    AgentEvent::CorrectAnswer,       AgentState::Happy},
    {AgentState::True,    AgentEvent::FeedbackStep,        AgentState::Happy},
    {AgentState::True,    AgentEvent::FeedbackTimeout,     AgentState::Standby},
    // ... transitions for Happy (C), Wrong (D), Upset (E), Lost (F), Wins (G) ...
};
```

### Step 1.3: How `dispatch()` & `update(dt)` Drive Automatic Behavior
```cpp
bool FloraAgentFSM::dispatch(AgentEvent event) {
    AgentState next = currentState_;
    if (!lookupTransition(currentState_, event, next)) {
        return false; // Event ignored in this state
    }
    enterState(next, event); // Updates state, logs to Logcat, fires callback!
    return true;
}

void FloraAgentFSM::update(float dt) {
    stateElapsed_ += dt;
    const auto& meta = metadataFor(currentState_);
    if (meta.autoDurationSec > 0.0f && stateElapsed_ >= meta.autoDurationSec) {
        if (meta.chainsToHappy) {
            dispatch(AgentEvent::FeedbackStep);    // True (B) -> Happy (C)
        } else {
            dispatch(AgentEvent::FeedbackTimeout); // Happy/Wrong/Upset -> Standby (A)
        }
    }
}
```

### Step 1.4: Wiring Gameplay Events & Audio to the FSM (`GameplayScreen.cpp`)
Notice how clean `GameplayScreen` stays because all FSM rules live inside `FloraAgentFSM`:

```cpp
// 1. Whenever the FSM changes state, automatically play the matching sound effect!
agentFsm_.setTransitionCallback([this](AgentState from, AgentState to, AgentEvent evt) {
    switch (to) {
        case AgentState::True:  engine_.audio().playEffect(SoundEffect::CollectCorrect); break;
        case AgentState::Happy: engine_.audio().playEffect(SoundEffect::CollectHappy);   break;
        case AgentState::Wrong: engine_.audio().playEffect(SoundEffect::TapWrong);       break;
        case AgentState::Upset: engine_.audio().playEffect(SoundEffect::AgentUpset);     break;
        case AgentState::Lost:  engine_.audio().playEffect(SoundEffect::MissionFail);    break;
        case AgentState::Wins:  engine_.audio().playEffect(SoundEffect::StageWin);       break;
        default: break;
    }
});

// 2. When a bubble is tapped, simply notify the FSM:
if (res.event == GameplayEventType::CorrectCollect) {
    agentFsm_.onPlayerCorrectTap();
} else if (res.event == GameplayEventType::WrongTap) {
    agentFsm_.onPlayerWrongTap(res.consecutiveWrong);
}

// 3. Draw Flora with state-specific animation & speech bubble via CompanionWidget:
companionWidget_.render(renderer, assets, agentFsm_, 155.0f, 558.0f, 206.0f, true);
```

**Tip for testing / demos:** Open Android Studio's **Logcat** and filter for `FloraAgentFSM` while playing—you will see every single formal state transition printed live, e.g.:
```text
FloraAgentFSM: [A:Standby] --(CorrectAnswer)--> [B:True]
FloraAgentFSM: [B:True] --(FeedbackStep)--> [C:Happy]
FloraAgentFSM: [C:Happy] --(FeedbackTimeout)--> [A:Standby]
FloraAgentFSM: [A:Standby] --(WrongAnswer)--> [D:Wrong]
FloraAgentFSM: [D:Wrong] --(RepeatedWrongAnswer)--> [E:Upset]
```

---

## Part 2: Saving Progress Locally (`ProgressManager`)

Android gives every app a private internal folder (`app_->activity->internalDataPath`) where no permissions are needed and saved files survive closing/restarting the app.

### Step 2.1: What Gets Saved (`storage/ProgressManager.h`)
```cpp
struct SaveData {
    int highestUnlockedStage = 1;                             // 1..10
    std::array<uint8_t, GameStateManager::kTotalStages> stageStars{}; // 1 = earned star
    bool musicEnabled = true;
    bool sfxEnabled = true;
    bool voiceEnabled = true;
};
```

### Step 2.2: Crash-Safe Atomic Writing (`storage/ProgressManager.cpp`)
```cpp
bool ProgressManager::save(const SaveData& data) const {
    // 1. Write everything to a TEMPORARY file first (flora_progress.tmp)
    std::ofstream out(tempFilePath_, std::ios::trunc);
    out << "version=1\n";
    out << "highestUnlockedStage=" << data.highestUnlockedStage << "\n";
    out << "stageStars=";
    for (uint8_t s : data.stageStars) out << (s != 0 ? '1' : '0');
    out << "\n";
    out << "musicEnabled=" << (data.musicEnabled ? 1 : 0) << "\n";
    out << "sfxEnabled=" << (data.sfxEnabled ? 1 : 0) << "\n";
    out << "voiceEnabled=" << (data.voiceEnabled ? 1 : 0) << "\n";
    out.flush();
    out.close();

    // 2. Atomically rename temp -> real save file (flora_progress.dat)
    return std::rename(tempFilePath_.c_str(), saveFilePath_.c_str()) == 0;
}
```

### Why write to `.tmp` and then `std::rename()`?
If the phone's battery dies halfway through writing directly to `flora_progress.dat`, the save file could become half-written and corrupt. Writing to `.tmp` and renaming it once complete guarantees the real save file is **always 100% intact**!

### Step 2.3: When `GameEngine` Loads & Saves Automatically
- **On Startup** (`GameEngine::GameEngine`): calls `loadProgress()` to restore unlocked stages, earned stars, and audio mute preferences.
- **After Any Change**: `GameEngine::saveProgress()` is called automatically when:
  - A stage is won or failed (`GameplayScreen.cpp`).
  - A toggle or Reset Progress is tapped (`SettingsScreen.cpp`).
  - The user backgrounds or exits the app (`APP_CMD_PAUSE` / `requestExit()`).

---

Congratulations! You have walked through the entire **Flora the Explorer** C++ codebase from `MainActivity.kt` all the way to the 7-state FSM and atomic save system!

**Previous:** [08. Gameplay Loop, Fisher-Yates Shuffle & Missions](08-gameplay-randomization-and-missions.md) | **Back to Start:** [Documentation Index](README.md)
