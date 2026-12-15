#include "screens/LearningCategoryScreen.h"

#include <cmath>

#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

LearningCategoryScreen::LearningCategoryScreen(GameEngine& engine) : engine_(engine) {
    flowersCardBtn_.configure(
            Rect::fromCenter(365.0f, 412.0f, 430.0f, 405.0f),
            "images/ui/floral_card.png");
    flowersCardBtn_.setPulse(true);

    fruitsCardBtn_.configure(
            Rect::fromCenter(915.0f, 412.0f, 430.0f, 405.0f),
            "images/ui/floral_card.png");
    fruitsCardBtn_.setPulse(true);

    backBtn_.configure(
            Rect::fromCenter(86.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_back.png");

    homeBtn_.configure(
            Rect::fromCenter(1194.0f, 80.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_home.png");
}

void LearningCategoryScreen::onEnter() {
    elapsed_ = 0.0f;
}

void LearningCategoryScreen::handleInput(const InputManager& input) {
    if (backBtn_.handleInput(input) || homeBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::MainMenu);
        return;
    }

    if (flowersCardBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.state().setLearningCategory(PlantCategory::Flowers);
        engine_.state().setLearningIndex(0);
        engine_.particles().emitBurst(365.0f, 412.0f, 20, Color::fromRGBA8(255, 118, 172));
        engine_.screens().transitionTo(ScreenId::FlowerLearning);
        return;
    }

    if (fruitsCardBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.state().setLearningCategory(PlantCategory::Fruits);
        engine_.state().setLearningIndex(0);
        engine_.particles().emitBurst(915.0f, 412.0f, 20, Color::WarmOrange());
        engine_.screens().transitionTo(ScreenId::FruitLearning);
        return;
    }
}

void LearningCategoryScreen::update(float dt) {
    elapsed_ += dt;
    flowersCardBtn_.update(dt);
    fruitsCardBtn_.update(dt);
    backBtn_.update(dt);
    homeBtn_.update(dt);
}

void LearningCategoryScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_farm_learn.png")) {
        renderer.drawBackground(*bg);
    }

    ui::drawAmbientGardenElements(renderer, assets, elapsed_);
    ui::drawWoodHeader(renderer, assets, 640.0f, 82.0f, 480.0f, 102.0f, "LEARN PLANTS", 40.0f);

    backBtn_.render(renderer, assets);
    homeBtn_.render(renderer, assets);

    // Left Category Card: Flower Plants
    flowersCardBtn_.render(renderer, assets);
    float sway = std::sin(elapsed_ * 2.5f) * 0.07f;
    if (auto sun = assets.getTexture("images/flowers/sunflower.png")) {
        renderer.drawSprite(*sun, 315.0f, 365.0f, 165.0f, 165.0f, -sway);
    }
    if (auto rose = assets.getTexture("images/flowers/rose.png")) {
        renderer.drawSprite(*rose, 418.0f, 375.0f, 165.0f, 165.0f, sway);
    }
    assets.font().drawText(
            renderer,
            "FLOWER PLANTS",
            365.0f,
            508.0f,
            34.0f,
            Color::fromRGBA8(222, 48, 102),
            TextAlign::Center);
    assets.font().drawText(
            renderer,
            "10 Flowers",
            365.0f,
            552.0f,
            26.0f,
            Color::fromRGBA8(56, 152, 48),
            TextAlign::Center);

    // Right Category Card: Fruit Plants
    fruitsCardBtn_.render(renderer, assets);
    float bob = std::sin(elapsed_ * 3.0f) * 6.0f;
    if (auto orange = assets.getTexture("images/fruits/orange.png")) {
        renderer.drawSprite(*orange, 862.0f, 372.0f + bob, 160.0f, 160.0f);
    }
    if (auto berry = assets.getTexture("images/fruits/strawberry.png")) {
        renderer.drawSprite(*berry, 972.0f, 368.0f - bob, 155.0f, 155.0f);
    }
    assets.font().drawText(
            renderer,
            "FRUIT PLANTS",
            915.0f,
            508.0f,
            34.0f,
            Color::WarmOrange(),
            TextAlign::Center);
    assets.font().drawText(
            renderer,
            "10 Fruits",
            915.0f,
            552.0f,
            26.0f,
            Color::fromRGBA8(56, 152, 48),
            TextAlign::Center);

    // Cheerful Flora helper in bottom-center
    if (auto floraTex = assets.getTexture("images/characters/flora_standby.png")) {
        float floraBob = std::sin(elapsed_ * 3.2f) * 6.0f;
        renderer.drawSprite(*floraTex, 640.0f, 616.0f - floraBob, 164.0f, 164.0f);
    }
    assets.font().drawText(
            renderer,
            "Pick a garden!",
            640.0f,
            688.0f,
            28.0f,
            Color::Gold(),
            TextAlign::Center);
}

bool LearningCategoryScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::MainMenu);
    return true;
}

} // namespace flora
