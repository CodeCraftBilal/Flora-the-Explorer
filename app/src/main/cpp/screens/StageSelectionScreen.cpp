#include "screens/StageSelectionScreen.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

StageSelectionScreen::StageSelectionScreen(GameEngine& engine) : engine_(engine) {
    // 2 rows x 5 columns matching Figure 11 of the research paper!
    constexpr float kStartX = 220.0f;
    constexpr float kStepX = 210.0f;
    constexpr float kRowY[2] = {295.0f, 505.0f};

    for (int i = 0; i < GameStateManager::kTotalStages; ++i) {
        int row = i / 5;
        int col = i % 5;
        float cx = kStartX + static_cast<float>(col) * kStepX;
        float cy = kRowY[row];

        stageBtns_[static_cast<size_t>(i)].configure(
                Rect::fromCenter(cx, cy, 148.0f, 148.0f),
                "images/ui/btn_circle_blue.png",
                "",
                std::to_string(i + 1),
                52.0f,
                Color::White());
    }

    backBtn_.configure(
            Rect::fromCenter(86.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_back.png");

    homeBtn_.configure(
            Rect::fromCenter(1194.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_home.png");
}

void StageSelectionScreen::refreshStageButtons() {
    auto& state = engine_.state();
    for (int i = 0; i < GameStateManager::kTotalStages; ++i) {
        int stageNum = i + 1;
        bool unlocked = state.isStageUnlocked(stageNum);
        auto& btn = stageBtns_[static_cast<size_t>(i)];
        btn.setBgTexture(unlocked ? "images/ui/btn_circle_blue.png" : "images/ui/btn_circle_locked.png");
        btn.setPulse(unlocked && stageNum == state.highestUnlockedStage());
        btn.setEnabled(true); // Keep clickable to show friendly locked hint
    }
}

void StageSelectionScreen::onEnter() {
    elapsed_ = 0.0f;
    lockedHintTimer_ = 0.0f;
    refreshStageButtons();
}

void StageSelectionScreen::handleInput(const InputManager& input) {
    if (backBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::PlayMenu);
        return;
    }

    if (homeBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::MainMenu);
        return;
    }

    for (int i = 0; i < GameStateManager::kTotalStages; ++i) {
        auto& btn = stageBtns_[static_cast<size_t>(i)];
        if (btn.handleInput(input)) {
            int stageNum = i + 1;
            if (engine_.state().isStageUnlocked(stageNum)) {
                engine_.audio().playEffect(SoundEffect::ButtonTap);
                engine_.particles().emitBurst(btn.bounds().centerX(), btn.bounds().centerY(), 20, Color::Gold());
                engine_.prepareStageMission(stageNum);
            } else {
                engine_.audio().playEffect(SoundEffect::TapWrong);
                lockedHintTimer_ = 2.0f;
            }
            return;
        }
    }
}

void StageSelectionScreen::update(float dt) {
    elapsed_ += dt;
    backBtn_.update(dt);
    homeBtn_.update(dt);
    for (auto& btn : stageBtns_) {
        btn.update(dt);
    }
    if (lockedHintTimer_ > 0.0f) {
        lockedHintTimer_ = std::max(0.0f, lockedHintTimer_ - dt);
    }
}

void StageSelectionScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();
    auto& state = engine_.state();

    if (auto bg = assets.getTexture("images/backgrounds/bg_stage_sky.png")) {
        renderer.drawBackground(*bg);
    }

    ui::drawAmbientGardenElements(renderer, assets, elapsed_);
    ui::drawWoodHeader(renderer, assets, 640.0f, 80.0f, 480.0f, 98.0f, "SELECT STAGE", 38.0f);

    backBtn_.render(renderer, assets);
    homeBtn_.render(renderer, assets);

    // Total stars counter pill
    if (auto starGold = assets.getTexture("images/ui/star_gold.png")) {
        renderer.drawSprite(*starGold, 995.0f, 80.0f, 52.0f, 52.0f);
    }
    std::string starText = std::to_string(state.totalStarsEarned()) + " / 10";
    assets.font().drawText(renderer, starText, 1070.0f, 80.0f, 34.0f, Color::Gold(), TextAlign::Center);

    // Draw all 10 stage badges + earned gold star crown above completed stages
    auto starGold = assets.getTexture("images/ui/star_gold.png");
    auto starEmpty = assets.getTexture("images/ui/star_empty.png");

    for (int i = 0; i < GameStateManager::kTotalStages; ++i) {
        int stageNum = i + 1;
        auto& btn = stageBtns_[static_cast<size_t>(i)];
        btn.render(renderer, assets);

        float cx = btn.bounds().centerX();
        float starY = btn.bounds().y - 16.0f;
        if (state.isStageCompleted(stageNum)) {
            if (starGold) {
                float bob = std::sin(elapsed_ * 3.5f + static_cast<float>(i)) * 4.0f;
                renderer.drawSprite(*starGold, cx, starY + bob, 54.0f, 54.0f);
            }
        } else if (state.isStageUnlocked(stageNum)) {
            if (starEmpty) {
                renderer.drawSprite(*starEmpty, cx, starY, 44.0f, 44.0f, 0.0f, Color::White(0.65f));
            }
        }
    }

    // Bottom helpful message
    if (lockedHintTimer_ > 0.0f) {
        assets.font().drawText(
                renderer,
                "Complete earlier stages to unlock this one!",
                640.0f,
                658.0f,
                32.0f,
                Color::WarmOrange(),
                TextAlign::Center);
    } else {
        assets.font().drawText(
                renderer,
                "Tap an unlocked stage to play!",
                640.0f,
                658.0f,
                32.0f,
                Color::Cream(),
                TextAlign::Center);
    }
}

bool StageSelectionScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::PlayMenu);
    return true;
}

} // namespace flora
