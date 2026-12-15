#include "screens/GameplayScreen.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "audio/AudioManager.h"
#include "core/GameEngine.h"
#include "data/PlantCatalog.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

GameplayScreen::GameplayScreen(GameEngine& engine) : engine_(engine) {
    pauseBtn_.configure(
            Rect::fromCenter(1216.0f, 58.0f, 82.0f, 82.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_list.png");

    resumeBtn_.configure(
            Rect::fromCenter(640.0f, 290.0f, 380.0f, 108.0f),
            "images/ui/btn_pill_green.png",
            "",
            "RESUME",
            36.0f,
            Color::White());
    resumeBtn_.setPulse(true);

    pauseStagesBtn_.configure(
            Rect::fromCenter(640.0f, 418.0f, 380.0f, 108.0f),
            "images/ui/btn_pill_blue.png",
            "",
            "STAGE SELECT",
            34.0f,
            Color::White());

    pauseMenuBtn_.configure(
            Rect::fromCenter(640.0f, 546.0f, 380.0f, 108.0f),
            "images/ui/btn_pill_orange.png",
            "",
            "MAIN MENU",
            34.0f,
            Color::White());

    // Bind FSM state transitions cleanly to AudioManager feedback
    agentFsm_.setTransitionCallback([this](AgentState /*from*/, AgentState to, AgentEvent /*evt*/) {
        switch (to) {
            case AgentState::True:
                engine_.audio().playEffect(SoundEffect::CollectCorrect);
                break;
            case AgentState::Happy:
                engine_.audio().playEffect(SoundEffect::CollectHappy);
                break;
            case AgentState::Wrong:
                engine_.audio().playEffect(SoundEffect::TapWrong);
                break;
            case AgentState::Upset:
                engine_.audio().playEffect(SoundEffect::AgentUpset);
                break;
            case AgentState::Lost:
                engine_.audio().playEffect(SoundEffect::MissionFail);
                break;
            case AgentState::Wins:
                if (controller_.mission().stageNumber >= GameStateManager::kTotalStages) {
                    engine_.audio().playEffect(SoundEffect::GameVictory);
                } else {
                    engine_.audio().playEffect(SoundEffect::StageWin);
                }
                break;
            case AgentState::Standby:
                break;
        }
    });
}

void GameplayScreen::onEnter() {
    elapsed_ = 0.0f;
    endDelayTimer_ = 0.0f;
    endTriggered_ = false;
    outcomeTransitioned_ = false;

    for (auto& p : popups_) {
        p.active = false;
    }

    engine_.state().setGameplayPaused(false);
    controller_.startMission(engine_.currentMission(), engine_.rng());
    agentFsm_.dispatch(AgentEvent::Reset);
}

void GameplayScreen::onExit() {
    engine_.state().setGameplayPaused(false);
}

void GameplayScreen::spawnPopup(Vec2 pos, const char* text, const Color& color) {
    auto& p = popups_[popupCursor_];
    popupCursor_ = (popupCursor_ + 1) % popups_.size();
    p.active = true;
    p.pos = pos;
    p.text = text;
    p.color = color;
    p.maxLife = 0.85f;
    p.life = p.maxLife;
}

void GameplayScreen::handleOutcomeTransition() {
    if (outcomeTransitioned_) return;
    outcomeTransitioned_ = true;

    if (controller_.outcome() == GameplayOutcome::Won) {
        int completedStage = controller_.mission().stageNumber;
        engine_.state().completeStage(completedStage);
        engine_.saveProgress();

        if (completedStage >= GameStateManager::kTotalStages) {
            engine_.screens().transitionTo(ScreenId::FinalVictory, 0.38f);
        } else {
            engine_.screens().transitionTo(ScreenId::StageSuccess, 0.34f);
        }
    } else if (controller_.outcome() == GameplayOutcome::Lost) {
        // Following the original research paper: failing any stage restarts campaign from Stage 1
        engine_.state().failStageAndRestartCampaign();
        engine_.saveProgress();
        engine_.screens().transitionTo(ScreenId::GameFailed, 0.38f);
    }
}

void GameplayScreen::handleInput(const InputManager& input) {
    if (engine_.state().isGameplayPaused()) {
        if (resumeBtn_.handleInput(input)) {
            engine_.audio().playEffect(SoundEffect::ButtonTap);
            engine_.state().setGameplayPaused(false);
            return;
        }
        if (pauseStagesBtn_.handleInput(input)) {
            engine_.audio().playEffect(SoundEffect::ButtonTap);
            engine_.state().setGameplayPaused(false);
            engine_.screens().transitionTo(ScreenId::StageSelection);
            return;
        }
        if (pauseMenuBtn_.handleInput(input)) {
            engine_.audio().playEffect(SoundEffect::ButtonTap);
            engine_.state().setGameplayPaused(false);
            engine_.screens().transitionTo(ScreenId::MainMenu);
            return;
        }
        return;
    }

    if (pauseBtn_.handleInput(input)) {
        if (!endTriggered_) {
            engine_.audio().playEffect(SoundEffect::ButtonTap);
            engine_.state().setGameplayPaused(true);
        }
        return;
    }

    if (endTriggered_) {
        return;
    }

    if (input.justPressed()) {
        GameplayTapResult res = controller_.handleTap(input.pressPos());
        if (res.event == GameplayEventType::CorrectCollect) {
            engine_.audio().playEffect(SoundEffect::BubblePop);
            agentFsm_.onPlayerCorrectTap();
            engine_.particles().emitBurst(res.pos.x, res.pos.y, 20, Color::Gold(), 250.0f);
            spawnPopup(res.pos, "+1!", Color::Gold());
        } else if (res.event == GameplayEventType::MissionComplete) {
            engine_.audio().playEffect(SoundEffect::BubblePop);
            agentFsm_.dispatch(AgentEvent::MissionComplete);
            endTriggered_ = true;
            endDelayTimer_ = 1.05f;
            engine_.particles().emitBurst(res.pos.x, res.pos.y, 32, Color::Gold(), 310.0f);
            engine_.particles().emitConfetti(260.0f, 1180.0f, 110.0f, 38);
            spawnPopup(res.pos, "GREAT!", Color::LeafGreen());
        } else if (res.event == GameplayEventType::WrongTap) {
            agentFsm_.onPlayerWrongTap(res.consecutiveWrong);
            engine_.particles().emitBurst(res.pos.x, res.pos.y, 10, Color::BerryRed(), 160.0f);
            spawnPopup(res.pos, res.consecutiveWrong >= 2 ? "Careful!" : "Oops!", Color::BerryRed());
        }
    }
}

void GameplayScreen::update(float dt) {
    elapsed_ += dt;
    pauseBtn_.update(dt);

    if (engine_.state().isGameplayPaused()) {
        resumeBtn_.update(dt);
        pauseStagesBtn_.update(dt);
        pauseMenuBtn_.update(dt);
        return;
    }

    agentFsm_.update(dt);

    for (auto& p : popups_) {
        if (!p.active) continue;
        p.life -= dt;
        p.pos.y -= 58.0f * dt;
        if (p.life <= 0.0f) {
            p.active = false;
        }
    }

    GameplayEventType evt = controller_.update(dt, engine_.rng());
    if (evt == GameplayEventType::MissionFailed && !endTriggered_) {
        endTriggered_ = true;
        endDelayTimer_ = 1.25f;
        agentFsm_.dispatch(AgentEvent::MissionFailed);
    }

    if (endTriggered_ && !outcomeTransitioned_) {
        endDelayTimer_ -= dt;
        if (endDelayTimer_ <= 0.0f) {
            handleOutcomeTransition();
        }
    }
}

void GameplayScreen::renderHud(Renderer& renderer) {
    auto& assets = engine_.assets();
    const StageMission& mission = controller_.mission();

    renderer.drawRect(renderer.viewLeft(), renderer.viewTop(), renderer.viewWidth(), 110.0f,
                      Color::fromRGBA8(28, 86, 22, 0.72f));

    std::string stageStr = "Stage " + std::to_string(mission.stageNumber);
    assets.font().drawText(renderer, stageStr, 36.0f, 56.0f, 34.0f, Color::Gold(), TextAlign::Left);

    const char* targetIconPath = PlantCatalog::byId(mission.targetPlantId).texturePath;
    auto targetIcon = assets.getTexture(targetIconPath);
    int req = controller_.requiredCount();
    int col = controller_.collectedCount();

    float iconStartX = 228.0f;
    float iconStep = (req <= 4) ? 58.0f : 48.0f;
    float iconSize = (req <= 4) ? 54.0f : 44.0f;

    if (targetIcon) {
        for (int i = 0; i < req; ++i) {
            float ix = iconStartX + static_cast<float>(i) * iconStep;
            bool earned = (i < col);
            Color tint = earned ? Color::White() : Color::fromRGBA8(45, 55, 45, 0.45f);
            float sz = earned ? (iconSize * 1.06f) : iconSize;
            renderer.drawSprite(*targetIcon, ix, 56.0f, sz, sz, 0.0f, tint);
        }
    }

    std::string countText = std::to_string(col) + " / " + std::to_string(req);
    float countX = iconStartX + static_cast<float>(req) * iconStep + 26.0f;
    assets.font().drawText(renderer, countText, countX, 56.0f, 34.0f, Color::White(), TextAlign::Left);

    assets.font().drawText(renderer, mission.instructionText, 785.0f, 56.0f, 30.0f, Color::Cream(), TextAlign::Center);

    int secLeft = static_cast<int>(std::ceil(controller_.remainingTime()));
    bool urgent = (secLeft <= 5 && controller_.outcome() == GameplayOutcome::InProgress);
    bool warning = (secLeft <= 10 && !urgent);
    float timerPulse = urgent ? (1.0f + 0.10f * std::sin(elapsed_ * 14.0f)) : 1.0f;

    Color badgeBg = urgent
            ? Color::fromRGBA8(192, 34, 38, 0.94f)
            : (warning ? Color::fromRGBA8(204, 114, 18, 0.92f) : Color::fromRGBA8(24, 54, 18, 0.92f));
    renderer.drawRect(1020.0f, 20.0f, 134.0f, 72.0f, badgeBg);

    std::string timerStr = std::to_string(secLeft) + "s";
    Color timerColor = urgent ? Color::Gold() : Color::White();
    assets.font().drawText(renderer, timerStr, 1087.0f, 56.0f, 38.0f * timerPulse, timerColor, TextAlign::Center);

    pauseBtn_.render(renderer, assets);
}

void GameplayScreen::renderBubbles(Renderer& renderer) {
    auto& assets = engine_.assets();
    auto bubbleOrb = assets.getTexture("images/ui/bubble_orb.png");

    for (const auto& b : controller_.bubbles()) {
        if (!b.active) continue;

        float scale = 1.0f;
        float alpha = 1.0f;

        if (b.popping) {
            float t = std::clamp(b.popTimer / 0.24f, 0.0f, 1.0f);
            scale = 1.0f + 0.45f * t;
            alpha = 1.0f - t;
        } else {
            if (b.age < 0.26f) {
                float t = b.age / 0.26f;
                scale = 0.25f + 0.75f * (1.0f - std::pow(1.0f - t, 3.0f));
            } else if (b.lifetime - b.age < 0.35f) {
                float t = std::max(0.0f, (b.lifetime - b.age) / 0.35f);
                scale = 0.65f + 0.35f * t;
                alpha = t;
            }
        }

        Color plantTint = Color::White(alpha);
        Color orbTint = Color::White(alpha);
        if (b.wrongShakeTimer > 0.0f) {
            plantTint = Color::fromRGBA8(255, 135, 135, alpha);
            orbTint = Color::fromRGBA8(255, 120, 120, alpha);
        }

        float diam = b.radius * 2.0f * scale;
        const PlantInfo& info = PlantCatalog::byId(b.plantId);
        if (auto plantTex = assets.getTexture(info.texturePath)) {
            float sway = std::sin(b.age * 2.4f + b.phase) * 0.07f;
            renderer.drawSprite(*plantTex, b.currentPos.x, b.currentPos.y, diam * 0.74f, diam * 0.74f, sway, plantTint);
        }
        if (bubbleOrb) {
            renderer.drawSprite(*bubbleOrb, b.currentPos.x, b.currentPos.y, diam, diam, 0.0f, orbTint);
        }
    }
}

void GameplayScreen::renderPauseOverlay(Renderer& renderer) {
    auto& assets = engine_.assets();

    renderer.drawRect(
            renderer.viewLeft(),
            renderer.viewTop(),
            renderer.viewWidth(),
            renderer.viewHeight(),
            Color::Black(0.62f));

    ui::drawWoodHeader(renderer, assets, 640.0f, 165.0f, 440.0f, 96.0f, "PAUSED", 42.0f);
    resumeBtn_.render(renderer, assets);
    pauseStagesBtn_.render(renderer, assets);
    pauseMenuBtn_.render(renderer, assets);
}

void GameplayScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_gameplay_tree.png")) {
        renderer.drawBackground(*bg);
    }

    renderBubbles(renderer);

    // Render 7-state Finite State Machine companion agent in bottom-left tree hollow
    companionWidget_.render(renderer, assets, agentFsm_, 155.0f, 558.0f, 206.0f, true);

    for (const auto& p : popups_) {
        if (!p.active) continue;
        float alpha = std::clamp(p.life / p.maxLife * 1.4f, 0.0f, 1.0f);
        assets.font().drawText(renderer, p.text, p.pos.x, p.pos.y, 40.0f, p.color.withAlpha(alpha), TextAlign::Center);
    }

    renderHud(renderer);

    if (engine_.state().isGameplayPaused()) {
        renderPauseOverlay(renderer);
    }
}

bool GameplayScreen::onBackPressed() {
    if (endTriggered_) return true;
    engine_.audio().playEffect(SoundEffect::ButtonTap);
    bool paused = engine_.state().isGameplayPaused();
    engine_.state().setGameplayPaused(!paused);
    return true;
}

} // namespace flora
