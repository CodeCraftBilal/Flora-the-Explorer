#include "screens/StageResultsScreens.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

// ==================== SCREEN 10: STAGE SUCCESS ====================

StageSuccessScreen::StageSuccessScreen(GameEngine& engine) : engine_(engine) {
    stageListBtn_.configure(
            Rect::fromCenter(560.0f, 560.0f, 126.0f, 126.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_list.png");

    nextStageBtn_.configure(
            Rect::fromCenter(820.0f, 560.0f, 320.0f, 120.0f),
            "images/ui/btn_pill_green.png",
            "",
            "NEXT STAGE",
            36.0f,
            Color::Gold());
    nextStageBtn_.setPulse(true);
}

void StageSuccessScreen::onEnter() {
    elapsed_ = 0.0f;
    engine_.particles().emitConfetti(220.0f, 1060.0f, 60.0f, 55);
    engine_.audio().playPronunciation("", "Congratulations! You earned a gold star!");
}

void StageSuccessScreen::handleInput(const InputManager& input) {
    if (stageListBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::StageSelection);
        return;
    }

    if (nextStageBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        int nextStage = std::min(GameStateManager::kTotalStages, engine_.state().lastCompletedStage() + 1);
        engine_.particles().emitBurst(nextStageBtn_.bounds().centerX(), nextStageBtn_.bounds().centerY(), 20, Color::Gold());
        engine_.prepareStageMission(nextStage);
        return;
    }
}

void StageSuccessScreen::update(float dt) {
    elapsed_ += dt;
    stageListBtn_.update(dt);
    nextStageBtn_.update(dt);
}

void StageSuccessScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_gameplay_tree.png")) {
        renderer.drawBackground(*bg);
    }

    // Celebratory header matching Figure 12
    float titleBounce = std::sin(elapsed_ * 4.0f) * 6.0f;
    assets.font().drawText(
            renderer,
            "CONGRATULATIONS!",
            640.0f,
            135.0f + titleBounce,
            60.0f,
            Color::Gold(),
            TextAlign::Center);

    std::string sub = "Stage " + std::to_string(engine_.state().lastCompletedStage()) +
            " Complete!  (+1 Star)";
    assets.font().drawText(renderer, sub, 640.0f, 212.0f, 34.0f, Color::White(), TextAlign::Center);

    // Big radiant earned gold star
    float pop = std::min(1.0f, elapsed_ / 0.45f);
    float starScale = 0.35f + 0.65f * (1.0f - std::pow(1.0f - pop, 3.0f));
    float starPulse = 1.0f + 0.06f * std::sin(elapsed_ * 5.0f);
    if (auto star = assets.getTexture("images/ui/star_gold.png")) {
        renderer.drawSprite(*star, 735.0f, 368.0f, 195.0f * starScale * starPulse, 195.0f * starScale * starPulse,
                            std::sin(elapsed_ * 2.5f) * 0.10f);
    }

    // Flora in Wins state cheering (Figure 12!)
    if (auto flora = assets.getTexture("images/characters/flora_wins.png")) {
        float jump = std::abs(std::sin(elapsed_ * 6.0f)) * 22.0f;
        renderer.drawSprite(*flora, 430.0f, 415.0f - jump, 260.0f, 260.0f);
    }

    stageListBtn_.render(renderer, assets);
    nextStageBtn_.render(renderer, assets);
}

bool StageSuccessScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::StageSelection);
    return true;
}

// ==================== SCREEN 11: GAME FAILED ====================

GameFailedScreen::GameFailedScreen(GameEngine& engine) : engine_(engine) {
    retryBtn_.configure(
            Rect::fromCenter(560.0f, 575.0f, 350.0f, 118.0f),
            "images/ui/btn_pill_green.png",
            "",
            "TRY STAGE 1",
            36.0f,
            Color::White());
    retryBtn_.setPulse(true);

    homeBtn_.configure(
            Rect::fromCenter(845.0f, 575.0f, 122.0f, 122.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_home.png");
}

void GameFailedScreen::onEnter() {
    elapsed_ = 0.0f;
    engine_.audio().playPronunciation("", "Oh no! Time is up. Let's try again from Stage 1!");
}

void GameFailedScreen::handleInput(const InputManager& input) {
    if (retryBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.particles().emitBurst(retryBtn_.bounds().centerX(), retryBtn_.bounds().centerY(), 18, Color::LeafGreen());
        engine_.startNewCampaign();
        return;
    }

    if (homeBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::MainMenu);
        return;
    }
}

void GameFailedScreen::update(float dt) {
    elapsed_ += dt;
    retryBtn_.update(dt);
    homeBtn_.update(dt);
}

void GameFailedScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_stage_sky.png")) {
        renderer.drawBackground(*bg);
    }

    assets.font().drawText(
            renderer,
            "MISSION FAILS!",
            640.0f,
            132.0f,
            62.0f,
            Color::BerryRed(),
            TextAlign::Center);

    std::string acquired = "Stars Acquired: " +
            std::to_string(engine_.state().starsBeforeFailure()) + " / 10";
    assets.font().drawText(renderer, acquired, 640.0f, 210.0f, 36.0f, Color::Gold(), TextAlign::Center);

    // Flora in Lost state with teardrops (Figure 13!)
    if (auto flora = assets.getTexture("images/characters/flora_lost.png")) {
        float droop = std::sin(elapsed_ * 2.5f) * 4.0f;
        renderer.drawSprite(*flora, 465.0f, 385.0f + droop, 250.0f, 250.0f);
    }

    // Empty dark star matching Figure 13
    if (auto starEmpty = assets.getTexture("images/ui/star_empty.png")) {
        renderer.drawSprite(*starEmpty, 765.0f, 370.0f, 175.0f, 175.0f);
    }

    assets.font().drawText(
            renderer,
            "Let's start fresh from Stage 1!",
            640.0f,
            482.0f,
            30.0f,
            Color::Cream(),
            TextAlign::Center);

    retryBtn_.render(renderer, assets);
    homeBtn_.render(renderer, assets);
}

bool GameFailedScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::MainMenu);
    return true;
}

// ==================== SCREEN 12: FINAL VICTORY (10 STARS!) ====================

FinalVictoryScreen::FinalVictoryScreen(GameEngine& engine) : engine_(engine) {
    playAgainBtn_.configure(
            Rect::fromCenter(490.0f, 608.0f, 330.0f, 114.0f),
            "images/ui/btn_pill_green.png",
            "",
            "PLAY AGAIN",
            36.0f,
            Color::Gold());
    playAgainBtn_.setPulse(true);

    stagesBtn_.configure(
            Rect::fromCenter(765.0f, 608.0f, 118.0f, 118.0f),
            "images/ui/btn_circle_blue.png",
            "images/ui/icon_list.png");

    homeBtn_.configure(
            Rect::fromCenter(915.0f, 608.0f, 118.0f, 118.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_home.png");
}

void FinalVictoryScreen::onEnter() {
    elapsed_ = 0.0f;
    confettiTimer_ = 0.0f;
    engine_.particles().emitConfetti(140.0f, 1140.0f, 40.0f, 80);
    engine_.audio().playPronunciation("", "Hooray! Mission Complete! You won all ten stars!");
}

void FinalVictoryScreen::handleInput(const InputManager& input) {
    if (playAgainBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.particles().emitBurst(playAgainBtn_.bounds().centerX(), playAgainBtn_.bounds().centerY(), 24, Color::Gold());
        engine_.startNewCampaign();
        return;
    }

    if (stagesBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::StageSelection);
        return;
    }

    if (homeBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::MainMenu);
        return;
    }
}

void FinalVictoryScreen::update(float dt) {
    elapsed_ += dt;
    playAgainBtn_.update(dt);
    stagesBtn_.update(dt);
    homeBtn_.update(dt);

    confettiTimer_ += dt;
    if (confettiTimer_ >= 1.1f) {
        confettiTimer_ = 0.0f;
        engine_.particles().emitConfetti(140.0f, 1140.0f, 30.0f, 24);
    }
}

void FinalVictoryScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_farm_learn.png")) {
        renderer.drawBackground(*bg);
    }

    ui::drawAmbientGardenElements(renderer, assets, elapsed_);

    float wave = std::sin(elapsed_ * 4.0f) * 6.0f;
    assets.font().drawText(
            renderer,
            "MISSION COMPLETE!",
            640.0f,
            106.0f + wave,
            62.0f,
            Color::BerryRed(),
            TextAlign::Center);

    assets.font().drawText(
            renderer,
            "Amazing Explorer! You earned 10 Stars!",
            640.0f,
            174.0f,
            32.0f,
            Color::Gold(),
            TextAlign::Center);

    // Flora celebrating proudly on the left
    if (auto flora = assets.getTexture("images/characters/flora_wins.png")) {
        float jump = std::abs(std::sin(elapsed_ * 6.5f)) * 22.0f;
        renderer.drawSprite(*flora, 210.0f, 395.0f - jump, 244.0f, 244.0f);
    }

    // 2 x 5 Golden Star Trophy Display (matching Figure 14!)
    if (auto star = assets.getTexture("images/ui/star_gold.png")) {
        constexpr float kStartX = 435.0f;
        constexpr float kStepX = 148.0f;
        constexpr float kRowY[2] = {305.0f, 445.0f};

        for (int i = 0; i < 10; ++i) {
            float delay = static_cast<float>(i) * 0.08f;
            float t = std::clamp((elapsed_ - delay) / 0.35f, 0.0f, 1.0f);
            float pop = (t > 0.0f) ? (0.3f + 0.7f * (1.0f - std::pow(1.0f - t, 3.0f))) : 0.0f;
            float shimmer = 1.0f + 0.06f * std::sin(elapsed_ * 5.0f + static_cast<float>(i) * 0.6f);

            int row = i / 5;
            int col = i % 5;
            float sx = kStartX + static_cast<float>(col) * kStepX;
            float sy = kRowY[row];
            float sz = 128.0f * pop * shimmer;
            if (sz > 1.0f) {
                renderer.drawSprite(*star, sx, sy, sz, sz, std::sin(elapsed_ * 2.5f + static_cast<float>(i)) * 0.08f);
            }
        }
    }

    playAgainBtn_.render(renderer, assets);
    stagesBtn_.render(renderer, assets);
    homeBtn_.render(renderer, assets);
}

bool FinalVictoryScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::MainMenu);
    return true;
}

} // namespace flora
