#include "core/GameEngine.h"

#include <algorithm>
#include <game-activity/GameActivity.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <jni.h>
#include <thread>

#include "AndroidOut.h"
#include "screens/GameplayScreen.h"
#include "screens/LearningCategoryScreen.h"
#include "screens/MainMenuScreen.h"
#include "screens/MissionIntroScreen.h"
#include "screens/PlantLearningScreen.h"
#include "screens/PlayMenuScreen.h"
#include "screens/SettingsScreen.h"
#include "screens/SplashScreen.h"
#include "screens/StageResultsScreens.h"
#include "screens/StageSelectionScreen.h"

namespace flora {

GameEngine::GameEngine(android_app* app) : app_(app) {
    if (app_ && app_->activity) {
        assets_.init(app_->activity->assetManager);
        storage_.init(app_->activity->internalDataPath);
    }

    audio_.init(assets_, [this](const char* text) {
        speakPronunciation(text);
    });

    loadProgress();

    missions_.resetCampaignDeck(rng_);
    currentMission_ = missions_.generateMissionForStage(state_.highestUnlockedStage(), rng_);
    registerScreens();
    screens_.setImmediate(ScreenId::Splash);
}

GameEngine::~GameEngine() {
    saveProgress();
    audio_.shutdown();
    assets_.onGlContextDestroyed();
    renderer_.destroySurface();
}

void GameEngine::registerScreens() {
    screens_.registerScreen(ScreenId::Splash, std::make_unique<SplashScreen>(*this));
    screens_.registerScreen(ScreenId::MainMenu, std::make_unique<MainMenuScreen>(*this));
    screens_.registerScreen(ScreenId::LearningCategory, std::make_unique<LearningCategoryScreen>(*this));
    screens_.registerScreen(
            ScreenId::FlowerLearning,
            std::make_unique<PlantLearningScreen>(*this, PlantCategory::Flowers));
    screens_.registerScreen(
            ScreenId::FruitLearning,
            std::make_unique<PlantLearningScreen>(*this, PlantCategory::Fruits));
    screens_.registerScreen(ScreenId::PlayMenu, std::make_unique<PlayMenuScreen>(*this));
    screens_.registerScreen(ScreenId::StageSelection, std::make_unique<StageSelectionScreen>(*this));
    screens_.registerScreen(ScreenId::MissionIntro, std::make_unique<MissionIntroScreen>(*this));
    screens_.registerScreen(ScreenId::Gameplay, std::make_unique<GameplayScreen>(*this));
    screens_.registerScreen(ScreenId::StageSuccess, std::make_unique<StageSuccessScreen>(*this));
    screens_.registerScreen(ScreenId::GameFailed, std::make_unique<GameFailedScreen>(*this));
    screens_.registerScreen(ScreenId::FinalVictory, std::make_unique<FinalVictoryScreen>(*this));
    screens_.registerScreen(ScreenId::Settings, std::make_unique<SettingsScreen>(*this));
}

void GameEngine::loadProgress() {
    SaveData data;
    if (storage_.load(data)) {
        state_.setHighestUnlockedStage(data.highestUnlockedStage);
        state_.setStageStars(data.stageStars);
        audio_.setMusicEnabled(data.musicEnabled);
        audio_.setSfxEnabled(data.sfxEnabled);
        audio_.setVoiceEnabled(data.voiceEnabled);
    }
}

void GameEngine::saveProgress() {
    SaveData data;
    data.highestUnlockedStage = state_.highestUnlockedStage();
    data.stageStars = state_.stageStars();
    data.musicEnabled = audio_.isMusicEnabled();
    data.sfxEnabled = audio_.isSfxEnabled();
    data.voiceEnabled = audio_.isVoiceEnabled();
    storage_.save(data);
}

void GameEngine::startNewCampaign() {
    state_.startNewCampaign();
    saveProgress();
    missions_.resetCampaignDeck(rng_);
    prepareStageMission(1);
}

void GameEngine::prepareStageMission(int stageNumber) {
    state_.setCurrentStage(stageNumber);
    currentMission_ = missions_.generateMissionForStage(state_.currentStage(), rng_);
    screens_.transitionTo(ScreenId::MissionIntro);
}

void GameEngine::handleAppCommand(int32_t cmd) {
    switch (cmd) {
        case APP_CMD_INIT_WINDOW: {
            if (app_ && app_->window) {
                if (renderer_.initSurface(app_->window)) {
                    assets_.onGlContextCreated();
                    hasWindow_ = true;
                    clockInitialized_ = false;
                }
            }
            break;
        }

        case APP_CMD_TERM_WINDOW: {
            hasWindow_ = false;
            assets_.onGlContextDestroyed();
            renderer_.destroySurface();
            break;
        }

        case APP_CMD_GAINED_FOCUS: {
            hasFocus_ = true;
            clockInitialized_ = false;
            if (isResumed_) {
                audio_.resume();
            }
            break;
        }

        case APP_CMD_LOST_FOCUS: {
            hasFocus_ = false;
            input_.resetState();
            audio_.pause();
            if (screens_.currentScreenId() == ScreenId::Gameplay) {
                state_.setGameplayPaused(true);
            }
            break;
        }

        case APP_CMD_RESUME: {
            isResumed_ = true;
            clockInitialized_ = false;
            if (hasFocus_) {
                audio_.resume();
            }
            break;
        }

        case APP_CMD_PAUSE:
        case APP_CMD_STOP: {
            isResumed_ = false;
            input_.resetState();
            audio_.pause();
            saveProgress();
            if (screens_.currentScreenId() == ScreenId::Gameplay) {
                state_.setGameplayPaused(true);
            }
            break;
        }

        default:
            break;
    }
}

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

    screens_.handleInput(input_);
    screens_.update(dt);
    particles_.update(dt);

    if (renderer_.beginFrame()) {
        screens_.render(renderer_);
        if (auto sparkle = assets_.getTexture("images/ui/particle_sparkle.png")) {
            particles_.render(renderer_, *sparkle);
        }
        renderer_.endFrame();
    }
}

void GameEngine::requestExit() {
    saveProgress();
    if (!app_ || !app_->activity) return;

    JavaVM* vm = app_->activity->vm;
    JNIEnv* env = nullptr;
    bool attached = false;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (vm->AttachCurrentThread(&env, nullptr) == JNI_OK) {
            attached = true;
        }
    }

    bool invokedJava = false;
    if (env) {
        jobject activityObj = app_->activity->javaGameActivity;
        jclass cls = env->GetObjectClass(activityObj);
        if (cls) {
            jmethodID mid = env->GetMethodID(cls, "exitGame", "()V");
            if (mid) {
                env->CallVoidMethod(activityObj, mid);
                invokedJava = true;
            }
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
            env->DeleteLocalRef(cls);
        }
    }

    if (attached) {
        vm->DetachCurrentThread();
    }

    if (!invokedJava) {
        GameActivity_finish(app_->activity);
    }
}

void GameEngine::speakPronunciation(const char* text) {
    if (!app_ || !app_->activity || !text || text[0] == '\0') return;
    if (!audio_.isVoiceEnabled()) return;

    JavaVM* vm = app_->activity->vm;
    JNIEnv* env = nullptr;
    bool attached = false;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (vm->AttachCurrentThread(&env, nullptr) == JNI_OK) {
            attached = true;
        }
    }

    if (env) {
        jobject activityObj = app_->activity->javaGameActivity;
        jclass cls = env->GetObjectClass(activityObj);
        if (cls) {
            jmethodID mid = env->GetMethodID(cls, "speakText", "(Ljava/lang/String;)V");
            if (mid) {
                jstring jText = env->NewStringUTF(text);
                if (jText) {
                    env->CallVoidMethod(activityObj, mid, jText);
                    env->DeleteLocalRef(jText);
                }
            }
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
            env->DeleteLocalRef(cls);
        }
    }

    if (attached) {
        vm->DetachCurrentThread();
    }
}

} // namespace flora
