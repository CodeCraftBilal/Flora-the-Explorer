#ifndef FLORATHEEXPLORER_CORE_GAMEENGINE_H
#define FLORATHEEXPLORER_CORE_GAMEENGINE_H

#include <chrono>
#include <cstdint>

#include "assets/AssetManager.h"
#include "audio/AudioManager.h"
#include "core/GameStateManager.h"
#include "gameplay/MissionManager.h"
#include "gameplay/RandomizationManager.h"
#include "graphics/ParticleSystem.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"
#include "screens/ScreenManager.h"
#include "storage/ProgressManager.h"

struct android_app;

namespace flora {

class GameEngine {
public:
    explicit GameEngine(android_app* app);
    ~GameEngine();

    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;

    void handleAppCommand(int32_t cmd);
    void stepFrame();

    void requestExit();
    void speakPronunciation(const char* text);

    // Campaign & Stage launch helpers
    void startNewCampaign();
    void prepareStageMission(int stageNumber);

    // Persistent local save/load
    void loadProgress();
    void saveProgress();

    Renderer& renderer() { return renderer_; }
    AssetManager& assets() { return assets_; }
    AudioManager& audio() { return audio_; }
    InputManager& input() { return input_; }
    GameStateManager& state() { return state_; }
    ScreenManager& screens() { return screens_; }
    ParticleSystem& particles() { return particles_; }
    RandomizationManager& rng() { return rng_; }
    MissionManager& missions() { return missions_; }
    ProgressManager& storage() { return storage_; }
    const StageMission& currentMission() const { return currentMission_; }

    android_app* app() const { return app_; }

private:
    void registerScreens();

    android_app* app_ = nullptr;
    Renderer renderer_;
    AssetManager assets_;
    AudioManager audio_;
    InputManager input_;
    GameStateManager state_;
    ScreenManager screens_;
    ParticleSystem particles_;
    RandomizationManager rng_;
    MissionManager missions_;
    ProgressManager storage_;
    StageMission currentMission_;

    bool hasWindow_ = false;
    bool hasFocus_ = true;
    bool isResumed_ = true;

    std::chrono::steady_clock::time_point lastFrameTime_;
    bool clockInitialized_ = false;
};

} // namespace flora

#endif // FLORATHEEXPLORER_CORE_GAMEENGINE_H
