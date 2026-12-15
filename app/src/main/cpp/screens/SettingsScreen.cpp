#include "screens/SettingsScreen.h"

#include <algorithm>
#include <cmath>

#include "audio/AudioManager.h"
#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

SettingsScreen::SettingsScreen(GameEngine& engine) : engine_(engine) {
    backBtn_.configure(
            Rect::fromCenter(86.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_back.png");

    homeBtn_.configure(
            Rect::fromCenter(1194.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_home.png");

    musicToggleBtn_.configure(
            Rect::fromCenter(730.0f, 252.0f, 440.0f, 102.0f),
            "images/ui/btn_pill_green.png",
            "",
            "MUSIC: ON",
            34.0f,
            Color::White());

    sfxToggleBtn_.configure(
            Rect::fromCenter(730.0f, 372.0f, 440.0f, 102.0f),
            "images/ui/btn_pill_green.png",
            "",
            "SOUND EFFECTS: ON",
            32.0f,
            Color::White());

    voiceToggleBtn_.configure(
            Rect::fromCenter(730.0f, 492.0f, 440.0f, 102.0f),
            "images/ui/btn_pill_green.png",
            "",
            "VOICE READING: ON",
            32.0f,
            Color::White());

    resetProgressBtn_.configure(
            Rect::fromCenter(730.0f, 612.0f, 440.0f, 96.0f),
            "images/ui/btn_pill_orange.png",
            "",
            "RESET PROGRESS",
            30.0f,
            Color::White());
}

void SettingsScreen::syncToggleVisuals() {
    auto& audio = engine_.audio();

    bool m = audio.isMusicEnabled();
    musicToggleBtn_.setBgTexture(m ? "images/ui/btn_pill_green.png" : "images/ui/btn_pill_red.png");
    musicToggleBtn_.setLabel(m ? "MUSIC: ON" : "MUSIC: OFF");

    bool s = audio.isSfxEnabled();
    sfxToggleBtn_.setBgTexture(s ? "images/ui/btn_pill_green.png" : "images/ui/btn_pill_red.png");
    sfxToggleBtn_.setLabel(s ? "SOUND EFFECTS: ON" : "SOUND EFFECTS: OFF");

    bool v = audio.isVoiceEnabled();
    voiceToggleBtn_.setBgTexture(v ? "images/ui/btn_pill_green.png" : "images/ui/btn_pill_red.png");
    voiceToggleBtn_.setLabel(v ? "VOICE READING: ON" : "VOICE READING: OFF");

    if (confirmResetArmed_) {
        resetProgressBtn_.setBgTexture("images/ui/btn_pill_red.png");
        resetProgressBtn_.setLabel("TAP AGAIN TO RESET");
    } else {
        resetProgressBtn_.setBgTexture("images/ui/btn_pill_orange.png");
        resetProgressBtn_.setLabel("RESET PROGRESS");
    }
}

void SettingsScreen::onEnter() {
    elapsed_ = 0.0f;
    confirmResetArmed_ = false;
    confirmTimer_ = 0.0f;
    feedbackTimer_ = 0.0f;
    feedbackLine_ = "Customize sound!";
    syncToggleVisuals();
}

void SettingsScreen::handleInput(const InputManager& input) {
    if (backBtn_.handleInput(input) || homeBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::MainMenu);
        return;
    }

    if (musicToggleBtn_.handleInput(input)) {
        confirmResetArmed_ = false;
        bool next = !engine_.audio().isMusicEnabled();
        engine_.audio().setMusicEnabled(next);
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.saveProgress();
        feedbackLine_ = next ? "Music turned ON!" : "Music muted!";
        feedbackTimer_ = 2.0f;
        syncToggleVisuals();
        return;
    }

    if (sfxToggleBtn_.handleInput(input)) {
        confirmResetArmed_ = false;
        bool next = !engine_.audio().isSfxEnabled();
        engine_.audio().setSfxEnabled(next);
        if (next) engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.saveProgress();
        feedbackLine_ = next ? "Sounds turned ON!" : "Sounds muted!";
        feedbackTimer_ = 2.0f;
        syncToggleVisuals();
        return;
    }

    if (voiceToggleBtn_.handleInput(input)) {
        confirmResetArmed_ = false;
        bool next = !engine_.audio().isVoiceEnabled();
        engine_.audio().setVoiceEnabled(next);
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.saveProgress();
        feedbackLine_ = next ? "Voice reading ON!" : "Voice reading OFF!";
        feedbackTimer_ = 2.0f;
        if (next) {
            engine_.audio().playPronunciation("", "Voice reading is on!");
        }
        syncToggleVisuals();
        return;
    }

    if (resetProgressBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        if (!confirmResetArmed_) {
            confirmResetArmed_ = true;
            confirmTimer_ = 3.5f;
            feedbackLine_ = "Sure? Tap again!";
            feedbackTimer_ = 3.5f;
        } else {
            confirmResetArmed_ = false;
            confirmTimer_ = 0.0f;
            engine_.state().startNewCampaign();
            engine_.saveProgress();
            engine_.particles().emitBurst(resetProgressBtn_.bounds().centerX(), resetProgressBtn_.bounds().centerY(), 18, Color::SkyBlue());
            feedbackLine_ = "Progress reset!";
            feedbackTimer_ = 2.5f;
        }
        syncToggleVisuals();
        return;
    }
}

void SettingsScreen::update(float dt) {
    elapsed_ += dt;
    backBtn_.update(dt);
    homeBtn_.update(dt);
    musicToggleBtn_.update(dt);
    sfxToggleBtn_.update(dt);
    voiceToggleBtn_.update(dt);
    resetProgressBtn_.update(dt);

    if (confirmResetArmed_) {
        confirmTimer_ -= dt;
        if (confirmTimer_ <= 0.0f) {
            confirmResetArmed_ = false;
            syncToggleVisuals();
        }
    }
    if (feedbackTimer_ > 0.0f) {
        feedbackTimer_ = std::max(0.0f, feedbackTimer_ - dt);
    }
}

void SettingsScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_stage_sky.png")) {
        renderer.drawBackground(*bg);
    }

    ui::drawAmbientGardenElements(renderer, assets, elapsed_);
    ui::drawWoodHeader(renderer, assets, 640.0f, 80.0f, 440.0f, 96.0f, "SETTINGS", 40.0f);

    backBtn_.render(renderer, assets);
    homeBtn_.render(renderer, assets);

    // Floral card backing for settings toggles
    if (auto card = assets.getTexture("images/ui/floral_card.png")) {
        renderer.drawSprite(*card, 730.0f, 432.0f, 590.0f, 520.0f);
    }

    musicToggleBtn_.render(renderer, assets);
    sfxToggleBtn_.render(renderer, assets);
    voiceToggleBtn_.render(renderer, assets);
    resetProgressBtn_.render(renderer, assets);

    // Friendly Flora helper on left side
    const char* floraPath = (feedbackTimer_ > 0.0f)
            ? "images/characters/flora_happy.png"
            : "images/characters/flora_standby.png";
    if (auto flora = assets.getTexture(floraPath)) {
        float bob = std::sin(elapsed_ * 3.0f) * 6.0f;
        renderer.drawSprite(*flora, 210.0f, 520.0f - bob, 232.0f, 232.0f);
    }

    ui::drawSpeechBubble(
            renderer,
            assets,
            245.0f,
            340.0f,
            325.0f,
            110.0f,
            feedbackLine_,
            "Saved automatically!",
            Color::fromRGBA8(46, 146, 44));
}

bool SettingsScreen::onBackPressed() {
    engine_.audio().playEffect(SoundEffect::ButtonTap);
    engine_.screens().transitionTo(ScreenId::MainMenu);
    return true;
}

} // namespace flora
