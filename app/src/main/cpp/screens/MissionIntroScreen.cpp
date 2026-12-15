#include "screens/MissionIntroScreen.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/GameEngine.h"
#include "data/PlantCatalog.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

MissionIntroScreen::MissionIntroScreen(GameEngine& engine) : engine_(engine) {
    backBtn_.configure(
            Rect::fromCenter(540.0f, 520.0f, 260.0f, 108.0f),
            "images/ui/btn_pill_orange.png",
            "",
            "BACK",
            36.0f,
            Color::White());

    startBtn_.configure(
            Rect::fromCenter(850.0f, 520.0f, 290.0f, 114.0f),
            "images/ui/btn_pill_green.png",
            "",
            "START!",
            40.0f,
            Color::Gold());
    startBtn_.setPulse(true);
}

void MissionIntroScreen::onEnter() {
    elapsed_ = 0.0f;
    engine_.audio().playPronunciation("", engine_.currentMission().spokenInstruction.c_str());
}

void MissionIntroScreen::handleInput(const InputManager& input) {
    if (backBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::StageSelection);
        return;
    }

    if (startBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::CollectCorrect);
        engine_.particles().emitBurst(startBtn_.bounds().centerX(), startBtn_.bounds().centerY(), 24, Color::Gold());
        engine_.screens().transitionTo(ScreenId::Gameplay);
        return;
    }
}

void MissionIntroScreen::update(float dt) {
    elapsed_ += dt;
    backBtn_.update(dt);
    startBtn_.update(dt);
}

void MissionIntroScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();
    const StageMission& mission = engine_.currentMission();

    if (auto bg = assets.getTexture("images/backgrounds/bg_gameplay_tree.png")) {
        renderer.drawBackground(*bg);
    }

    // Flora standing happily by the tree hollow (inspired by Figure 9 & 10)
    if (auto floraTex = assets.getTexture("images/characters/flora_standby.png")) {
        float bob = std::sin(elapsed_ * 3.0f) * 5.0f;
        renderer.drawSprite(*floraTex, 155.0f, 545.0f - bob, 200.0f, 200.0f);
    }

    // Stage banner header
    std::string stageTitle = "STAGE " + std::to_string(mission.stageNumber) + " MISSION";
    ui::drawWoodHeader(renderer, assets, 700.0f, 82.0f, 500.0f, 92.0f, stageTitle, 36.0f);

    // Big fluffy white cloud mission banner (matching Figure 9!)
    float pop = std::min(1.0f, elapsed_ / 0.35f);
    float cloudScale = 0.85f + 0.15f * (1.0f - std::pow(1.0f - pop, 3.0f));
    if (auto cloud = assets.getTexture("images/ui/cloud_banner.png")) {
        renderer.drawSprite(*cloud, 700.0f, 340.0f, 820.0f * cloudScale, 420.0f * cloudScale);
    }

    // Large mission instruction text (e.g., "Collect 3 Bananas")
    assets.font().drawText(
            renderer,
            mission.instructionText,
            700.0f,
            234.0f,
            46.0f * cloudScale,
            Color::WarmOrange(),
            TextAlign::Center);

    // Visual representation of the required object(s) & quantity!
    float floatY = std::sin(elapsed_ * 3.2f) * 7.0f;
    if (mission.type == MissionType::CategoryFlowers) {
        if (auto f1 = assets.getTexture("images/flowers/sunflower.png")) {
            renderer.drawSprite(*f1, 610.0f, 355.0f + floatY, 130.0f, 130.0f);
        }
        if (auto f2 = assets.getTexture("images/flowers/rose.png")) {
            renderer.drawSprite(*f2, 715.0f, 355.0f - floatY, 130.0f, 130.0f);
        }
        if (auto f3 = assets.getTexture("images/flowers/tulips.png")) {
            renderer.drawSprite(*f3, 820.0f, 355.0f + floatY, 130.0f, 130.0f);
        }
    } else if (mission.type == MissionType::CategoryFruits) {
        if (auto r1 = assets.getTexture("images/fruits/banana.png")) {
            renderer.drawSprite(*r1, 610.0f, 355.0f + floatY, 130.0f, 130.0f);
        }
        if (auto r2 = assets.getTexture("images/fruits/apple.png")) {
            renderer.drawSprite(*r2, 715.0f, 355.0f - floatY, 130.0f, 130.0f);
        }
        if (auto r3 = assets.getTexture("images/fruits/strawberry.png")) {
            renderer.drawSprite(*r3, 820.0f, 355.0f + floatY, 130.0f, 130.0f);
        }
    } else {
        const PlantInfo& info = PlantCatalog::byId(mission.targetPlantId);
        if (auto plantTex = assets.getTexture(info.texturePath)) {
            renderer.drawSprite(*plantTex, 645.0f, 356.0f + floatY, 165.0f, 165.0f);
        }
        std::string qty = "x " + std::to_string(mission.requiredCount);
        assets.font().drawText(
                renderer,
                qty,
                785.0f,
                356.0f,
                64.0f,
                info.accentColor,
                TextAlign::Center);
    }

    // Time limit cue
    std::string timeCue = "Time: " + std::to_string(static_cast<int>(mission.timeLimitSeconds)) + " seconds";
    assets.font().drawText(
            renderer,
            timeCue,
            700.0f,
            444.0f,
            26.0f,
            Color::fromRGBA8(64, 148, 56),
            TextAlign::Center);

    backBtn_.render(renderer, assets);
    startBtn_.render(renderer, assets);
}

bool MissionIntroScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::StageSelection);
    return true;
}

} // namespace flora
