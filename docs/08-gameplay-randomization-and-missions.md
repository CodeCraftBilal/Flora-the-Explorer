# 08. Gameplay Loop, Fisher-Yates Shuffle & Missions

This guide explains the three C++ modules that power all 10 gameplay stages:
1. **`RandomizationManager`** — Fisher-Yates shuffle (`shuffle random` from the paper).
2. **`MissionManager`** — Progressive difficulty scaling across Stages 1–10.
3. **`GameplayController`** — Bubble spawning, hit-testing, scoring, timer, and win/fail outcomes.

---

## Step 1: Fisher-Yates Shuffle (`RandomizationManager`)

The research paper specifies a **shuffle random** algorithm so children cannot memorize where bubbles appear or which plant comes next. Here is how `RandomizationManager::shuffle()` (`app/src/main/cpp/gameplay/RandomizationManager.h`) implements the classic **Fisher-Yates algorithm** in $O(n)$ time:

```cpp
// app/src/main/cpp/gameplay/RandomizationManager.h
template <typename T>
void shuffle(T* data, size_t count) {
    if (!data || count <= 1) return;
    // Walk backwards from the last element to index 1
    for (size_t i = count - 1; i > 0; --i) {
        std::uniform_int_distribution<size_t> dist(0, i);
        size_t j = dist(rng_); // Pick any random index from 0..i (inclusive)
        if (i != j) {
            T tmp = std::move(data[i]);
            data[i] = std::move(data[j]);
            data[j] = std::move(tmp);
        }
    }
}
```

### Step-by-step explanation:
1. `rng_` is a `std::mt19937` Mersenne Twister seeded from hardware entropy (`std::random_device`) + nanosecond clock time so every play session is genuinely unique.
2. Walking backwards from `i = count - 1` down to `1` and swapping `data[i]` with a random `j` in `[0, i]` guarantees **every permutation is mathematically equally likely** (no bias!).
3. We use this same function in two places:
   - Shuffling a 20-card deck of plants in `MissionManager` so consecutive stages never repeat the same plant.
   - Shuffling all unoccupied screen slots in `GameplayController` before spawning bubbles so positions can never be memorized.

---

## Step 2: Progressive 10-Stage Missions (`MissionManager`)

`MissionManager::generateMissionForStage(int stageNumber, RandomizationManager& rng)` (`app/src/main/cpp/gameplay/MissionManager.cpp`) builds a `StageMission` struct tailored to each stage `1..10`:

| Stage | Target Qty | Time Limit | Max Bubbles | Bubble Lifetime | Mission Style |
| :-: | :-: | :-: | :-: | :-: | :--- |
| **1** | 2 | 30s | 4 | 4.8s | Random specific plant (e.g., *"Collect 2 Bananas"*) |
| **2–3** | 3 | 30s–28s | 4–5 | 4.5s–4.2s | Random specific plant |
| **4** | 4 | 28s | 5 | 4.0s | Category mission: *"Collect 4 Flowers"* |
| **5–6** | 4 | 27s–26s | 6 | 3.8s–3.6s | Random specific plant |
| **7** | 5 | 26s | 6 | 3.4s | Category mission: *"Find 5 Fruits"* |
| **8** | 5 | 25s | 7 | 3.2s | Random specific plant |
| **9–10** | 6 | 25s–24s | 7 | 3.0s–2.9s | Random specific plant (Stage 10 finale!) |

### Checking if a tapped plant matches the mission:
```cpp
bool MissionManager::matchesMission(const StageMission& mission, int plantId) {
    const PlantInfo& info = PlantCatalog::byId(plantId);
    switch (mission.type) {
        case MissionType::SpecificPlant:   return plantId == mission.targetPlantId;
        case MissionType::CategoryFlowers: return info.category == PlantCategory::Flowers;
        case MissionType::CategoryFruits:  return info.category == PlantCategory::Fruits;
    }
    return false;
}
```

---

## Step 3: Non-Overlapping Bubble Spawning & Alternating Waves (`GameplayController`)

To guarantee bubbles **never overlap each other**, **never cover the top HUD**, and **never block Flora** in the bottom-left corner, `GameplayController` defines **11 well-spaced candidate slots** (`kSpawnSlots`) across the open garden sky:

```cpp
// app/src/main/cpp/gameplay/GameplayController.cpp
void GameplayController::refillBubbles(RandomizationManager& rng, bool initialWave) {
    // 1. Gather all currently empty slots (0..10)
    std::vector<int> freeSlots;
    for (int s = 0; s < kSlotCount; ++s) {
        if (!isSlotOccupied(s)) freeSlots.push_back(s);
    }

    // 2. Apply Fisher-Yates shuffle so new bubbles appear in unpredictable slots!
    rng.shuffle(freeSlots);

    // 3. Always guarantee at least 1–2 valid target bubbles are on screen (fairness!)
    int remainingToCollect = std::max(1, mission_.requiredCount - collectedCount_);
    int minDesiredTargets = std::min(remainingToCollect, (desiredTotal >= 6) ? 2 : 1);

    // 4. Spawn targets + random distractors with staggered random lifetimes
    ...
}
```

### Why bubbles appear and disappear alternately:
Each bubble receives a slightly randomized lifetime (`mission_.bubbleLifetimeSeconds * [0.80..1.25]`). When `b.age >= b.lifetime`, that bubble fades out and disappears, freeing its slot; `0.32` seconds later, `refillBubbles()` picks a **freshly shuffled slot** and spawns a new object. That directly fulfills the research paper's requirement that players cannot memorize object positions!

---

## Step 4: Touch Hit-Testing, Scoring & the Fail-Restart Rule

When the child taps the screen during active play, `GameplayController::handleTap(Vec2 virtualPos)` checks the circular distance to every active bubble:

```cpp
// app/src/main/cpp/gameplay/GameplayController.cpp
float dx = virtualPos.x - b.currentPos.x;
float dy = virtualPos.y - b.currentPos.y;
float distSq = dx * dx + dy * dy;
float hitR = b.radius * 1.18f; // 18% larger hit circle for young children's fingers!
if (distSq <= hitR * hitR && distSq < bestDistSq) {
    hitIndex = static_cast<int>(i);
}
```

- **If `hit.isTarget` is `true`:**
  - Starts the bubble's pop animation (`hit.popping = true`), increments `collectedCount_`, and resets `consecutiveWrong_ = 0`.
  - If `collectedCount_ >= mission_.requiredCount`, returns `GameplayEventType::MissionComplete`! Otherwise returns `GameplayEventType::CorrectCollect`.
- **If `hit.isTarget` is `false`:**
  - Does **NOT** increment `collectedCount_`!
  - Triggers a 0.45s red wobble (`hit.wrongShakeTimer = 0.45f`), increments `consecutiveWrong_`, and returns `GameplayEventType::WrongTap` so the FSM reacts immediately.
- **When `remainingTime_` reaches `0`:**
  - Returns `GameplayEventType::MissionFailed`.
  - `GameplayScreen` calls `engine_.state().failStageAndRestartCampaign()` (which records `starsBeforeFailure_`, resets `highestUnlockedStage_ = 1` and `stageStars` to `0` per the research paper's rule, and saves to disk) before showing `GameFailedScreen`!

---

**Previous:** [07. Learning Mode & Plant Catalog](07-learning-mode-and-plant-catalog.md) | **Next:** [09. The 7-State Finite State Machine (FSM) & Saving Progress](09-fsm-agent-and-saving-progress.md)
