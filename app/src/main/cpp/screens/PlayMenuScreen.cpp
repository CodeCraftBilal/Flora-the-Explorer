#include "screens/PlayMenuScreen.h"

#include <cmath>
#include <string>

#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

PlayMenuScreen::PlayMenuScreen(GameEngine& engine) : engine_(engine) {
    startGameBtn_.configure(
            Rect::fromCenter(760.0f, 250.0f, 440.0f, 126.0f),
            "images/ui/btn_pill_green.png",
            "",
            "START GAME",
            38.0f,
            Color::White());
    startGameBtn_.setPulse(true);

    continueGameBtn_.configure(
            Rect::fromCenter(760.0f, 404.0f, 440.0f, 126.0f),
            "images/ui/btn_pill_orange.png",
            "",
            "CONTINUE",
            38.0f,
            Color::White());

    selectStageBtn_.configure(
            Rect::fromCenter(760.0f, 558.0f, 440.0f, 126.0f),
            "images/ui/btn_pill_blue.png",
            "",
            "SELECT STAGE",
            36.0f,
            Color::White());

    backBtn_.configure(
            Rect::fromCenter(86.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_back.png");

    homeBtn_.configure(
            Rect::fromCenter(1194.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_home.png");
}

void PlayMenuScreen::onEnter() {
    elapsed_ = 0.0f;

    bool canContinue = engine_.state().hasSavedProgress();
    continueGameBtn_.setEnabled(canContinue);
    if (canContinue) {
        std::string label = "CONTINUE (STAGE " +
                std::to_string(engine_.state().highestUnlockedStage()) + ")";
        continueGameBtn_.setLabel(label);
    } else {
        continueGameBtn_.setLabel("CONTINUE");
    }
}

void PlayMenuScreen::handleInput(const InputManager& input) {
    if (backBtn_.handleInput(input) || homeBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::MainMenu);
        return;
    }

    if (startGameBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.particles().emitBurst(startGameBtn_.bounds().centerX(), startGameBtn_.bounds().centerY(), 20, Color::Gold());
        engine_.startNewCampaign();
        return;
    }

    if (continueGameBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.particles().emitBurst(continueGameBtn_.bounds().centerX(), continueGameBtn_.bounds().centerY(), 20, Color::WarmOrange());
        engine_.prepareStageMission(engine_.state().highestUnlockedStage());
        return;
    }

    if (selectStageBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.particles().emitBurst(selectStageBtn_.bounds().centerX(), selectStageBtn_.bounds().centerY(), 16, Color::SkyBlue());
        engine_.screens().transitionTo(ScreenId::StageSelection);
        return;
    }
}

void PlayMenuScreen::update(float dt) {
    elapsed_ += dt;
    startGameBtn_.update(dt);
    continueGameBtn_.update(dt);
    selectStageBtn_.update(dt);
    backBtn_.update(dt);
    homeBtn_.update(dt);
}

void PlayMenuScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_main_menu.png")) {
        renderer.drawBackground(*bg);
    }

    ui::drawAmbientGardenElements(renderer, assets, elapsed_);
    ui::drawWoodHeader(renderer, assets, 640.0f, 82.0f, 480.0f, 100.0f, "PLAY GARDEN", 40.0f);

    backBtn_.render(renderer, assets);
    homeBtn_.render(renderer, assets);

    // Flora companion cheering on the left
    if (auto floraTex = assets.getTexture("images/characters/flora_happy.png")) {
        float bob = std::abs(std::sin(elapsed_ * 4.0f)) * 10.0f;
        renderer.drawSprite(*floraTex, 245.0f, 520.0f - bob, 244.0f, 244.0f);
    }

    std::string starSummary = "Stars: " + std::to_string(engine_.state().totalStarsEarned()) + " / 10";
    ui::drawSpeechBubble(
            renderer,
            assets,
            290.0f,
            335.0f,
            345.0f,
            118.0f,
            "Ready to explore?",
            starSummary,
            Color::fromRGBA8(48, 146, 42));

    startGameBtn_.render(renderer, assets);
    continueGameBtn_.render(renderer, assets);
    selectStageBtn_.render(renderer, assets);
}

bool PlayMenuScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::MainMenu);
    return true;
}

} // namespace flora
