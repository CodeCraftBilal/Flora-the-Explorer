#include "screens/SplashScreen.h"

#include <algorithm>
#include <cmath>

#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

SplashScreen::SplashScreen(GameEngine& engine) : engine_(engine) {}

void SplashScreen::onEnter() {
    elapsed_ = 0.0f;
    transitioned_ = false;
}

void SplashScreen::handleInput(const InputManager& input) {
    if (input.justPressed()) {
        Vec2 p = input.pressPos();
        engine_.particles().emitBurst(p.x, p.y, 22, Color::Gold(), 260.0f);

        if (!transitioned_ && elapsed_ > 0.35f && engine_.screens().hasScreen(ScreenId::MainMenu)) {
            transitioned_ = true;
            engine_.screens().transitionTo(ScreenId::MainMenu, 0.35f);
        }
    }
}

void SplashScreen::update(float dt) {
    elapsed_ += dt;

    if (!transitioned_ && elapsed_ >= 2.6f && engine_.screens().hasScreen(ScreenId::MainMenu)) {
        transitioned_ = true;
        engine_.screens().transitionTo(ScreenId::MainMenu, 0.40f);
    }
}

void SplashScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_splash.png")) {
        renderer.drawBackground(*bg);
    }

    // Drifting ambient clouds
    if (auto cloud = assets.getTexture("images/ui/cloud_puff.png")) {
        float c1x = std::fmod(180.0f + elapsed_ * 22.0f, 1520.0f) - 120.0f;
        float c2x = std::fmod(860.0f + elapsed_ * 16.0f, 1520.0f) - 120.0f;
        renderer.drawSprite(*cloud, c1x, 120.0f, 230.0f, 115.0f, 0.0f, Color::White(0.92f));
        renderer.drawSprite(*cloud, c2x, 155.0f, 190.0f, 95.0f, 0.0f, Color::White(0.88f));
    }

    // Animated logo pop-in + gentle float
    float pop = std::min(1.0f, elapsed_ / 0.55f);
    float easeOutBack = 1.0f + 2.2f * std::pow(pop - 1.0f, 3.0f) + 1.2f * std::pow(pop - 1.0f, 2.0f);
    float bobY = std::sin(elapsed_ * 2.6f) * 8.0f;

    if (auto logo = assets.getTexture("images/ui/title_logo.png")) {
        renderer.drawSprite(
                *logo,
                640.0f,
                220.0f + bobY,
                660.0f * easeOutBack,
                220.0f * easeOutBack);
    }

    // Decorative flowers flanking Flora
    if (auto sun = assets.getTexture("images/flowers/sunflower.png")) {
        float sway = std::sin(elapsed_ * 3.0f) * 0.08f;
        renderer.drawSprite(*sun, 380.0f, 520.0f, 150.0f, 150.0f, sway);
    }
    if (auto rose = assets.getTexture("images/flowers/rose.png")) {
        float sway = -std::sin(elapsed_ * 2.8f) * 0.08f;
        renderer.drawSprite(*rose, 900.0f, 520.0f, 150.0f, 150.0f, sway);
    }

    // Companion Flora cheerfully welcoming the player
    if (auto flora = assets.getTexture("images/characters/flora_happy.png")) {
        float bounce = std::abs(std::sin(elapsed_ * 4.2f)) * 14.0f;
        renderer.drawSprite(*flora, 640.0f, 495.0f - bounce, 230.0f, 230.0f);
    }

    // Fluttering butterfly
    if (auto bf = assets.getTexture("images/ui/butterfly.png")) {
        float bx = 640.0f + std::cos(elapsed_ * 1.4f) * 290.0f;
        float by = 340.0f + std::sin(elapsed_ * 2.8f) * 45.0f;
        float flap = 0.82f + 0.18f * std::sin(elapsed_ * 16.0f);
        renderer.drawSprite(*bf, bx, by, 76.0f * flap, 76.0f, std::sin(elapsed_ * 2.8f) * 0.15f);
    }

    // Loading / welcome prompt
    float pulseAlpha = 0.65f + 0.35f * std::sin(elapsed_ * 4.5f);
    assets.font().drawText(
            renderer,
            "Let's Explore Plants!",
            640.0f,
            655.0f,
            40.0f,
            Color::Cream(pulseAlpha),
            TextAlign::Center);
}

} // namespace flora
