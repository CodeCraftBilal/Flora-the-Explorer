#include "screens/MainMenuScreen.h"

#include <algorithm>
#include <cmath>

#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

namespace {

constexpr const char* kWelcomeLine1[] = {
        "Hi! I'm Flora!",
        "Let's learn",
        "Ready to play",
        "Tap me anytime!"
};

constexpr const char* kWelcomeLine2[] = {
        "Let's explore!",
        "flowers & fruits!",
        "in the garden?",
        "Yay! Adventure!"
};

constexpr int kWelcomeCount = 4;

constexpr float kModalCenterX = 640.0f;
constexpr float kModalCenterY = 365.0f;
constexpr float kModalWidth = 680.0f;
constexpr float kModalHeight = 420.0f;

} // namespace

MainMenuScreen::MainMenuScreen(GameEngine& engine) : engine_(engine) {
    playBtn_.configure(
            Rect::fromCenter(590.0f, 468.0f, 236.0f, 236.0f),
            "images/ui/sunflower_btn.png",
            "images/ui/icon_play.png");
    playBtn_.setIconScale(0.44f);
    playBtn_.setPulse(true);

    learnBtn_.configure(
            Rect::fromCenter(905.0f, 468.0f, 236.0f, 236.0f),
            "images/ui/sunflower_btn.png",
            "images/ui/icon_book.png");
    learnBtn_.setIconScale(0.46f);
    learnBtn_.setPulse(true);

    settingsBtn_.configure(
            Rect::fromCenter(86.0f, 82.0f, 104.0f, 104.0f),
            "images/ui/btn_circle_blue.png",
            "images/ui/icon_settings.png");
    settingsBtn_.setIconScale(0.56f);

    exitBtn_.configure(
            Rect::fromCenter(1194.0f, 82.0f, 104.0f, 104.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_exit.png");
    exitBtn_.setIconScale(0.52f);

    confirmStayBtn_.configure(
            Rect::fromCenter(500.0f, 476.0f, 240.0f, 98.0f),
            "images/ui/btn_pill_green.png",
            "",
            "STAY",
            36.0f,
            Color::White());
    confirmStayBtn_.setPulse(true);

    confirmQuitBtn_.configure(
            Rect::fromCenter(780.0f, 476.0f, 240.0f, 98.0f),
            "images/ui/btn_pill_red.png",
            "",
            "QUIT",
            36.0f,
            Color::White());
}

void MainMenuScreen::onEnter() {
    elapsed_ = 0.0f;
    floraHappyTimer_ = 1.6f;
    messageIndex_ = 0;
    messageCycleTimer_ = 4.2f;
    showExitConfirm_ = false;
    modalAnim_ = 0.0f;
}

void MainMenuScreen::openExitModal() {
    showExitConfirm_ = true;
    modalAnim_ = 0.0f;
}

void MainMenuScreen::closeExitModal() {
    showExitConfirm_ = false;
    modalAnim_ = 0.0f;
    floraHappyTimer_ = 1.0f;
}

void MainMenuScreen::handleInput(const InputManager& input) {
    // When exit confirmation modal is open, consume all touches so accidental menu clicks cannot pass through
    if (showExitConfirm_) {
        if (confirmStayBtn_.handleInput(input)) {
            engine_.audio().playEffect(SoundEffect::ButtonTap);
            closeExitModal();
            return;
        }
        if (confirmQuitBtn_.handleInput(input)) {
            engine_.audio().playEffect(SoundEffect::ButtonTap);
            engine_.requestExit();
            return;
        }
        // Tapping outside the modal card safely cancels quitting
        const Rect modalRect = Rect::fromCenter(kModalCenterX, kModalCenterY, kModalWidth, kModalHeight);
        if (input.justPressed() && !modalRect.contains(input.pressPos().x, input.pressPos().y)) {
            engine_.audio().playEffect(SoundEffect::ButtonTap);
            closeExitModal();
        }
        return;
    }

    if (playBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.particles().emitBurst(playBtn_.bounds().centerX(), playBtn_.bounds().centerY(), 20, Color::Gold());
        if (engine_.screens().hasScreen(ScreenId::PlayMenu)) {
            engine_.screens().transitionTo(ScreenId::PlayMenu);
        }
        return;
    }

    if (learnBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.particles().emitBurst(learnBtn_.bounds().centerX(), learnBtn_.bounds().centerY(), 20, Color::LeafGreen());
        engine_.screens().transitionTo(ScreenId::LearningCategory);
        return;
    }

    if (settingsBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.particles().emitBurst(settingsBtn_.bounds().centerX(), settingsBtn_.bounds().centerY(), 14, Color::SkyBlue());
        if (engine_.screens().hasScreen(ScreenId::Settings)) {
            engine_.screens().transitionTo(ScreenId::Settings);
        }
        return;
    }

    if (exitBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        openExitModal();
        return;
    }

    // Tapping Flora companion makes her cheer & greet the child!
    const Rect floraRect = Rect::fromCenter(205.0f, 540.0f, 230.0f, 240.0f);
    if (input.justPressed() && floraRect.contains(input.pressPos().x, input.pressPos().y)) {
        engine_.audio().playEffect(SoundEffect::CollectHappy);
        floraHappyTimer_ = 1.8f;
        messageIndex_ = (messageIndex_ + 1) % kWelcomeCount;
        messageCycleTimer_ = 4.5f;
        engine_.particles().emitBurst(205.0f, 470.0f, 16, Color::Gold(), 210.0f);
        engine_.audio().playPronunciation("", "Hi! I am Flora the Explorer!");
    }
}

void MainMenuScreen::update(float dt) {
    elapsed_ += dt;

    if (showExitConfirm_) {
        modalAnim_ = std::min(1.0f, modalAnim_ + dt / 0.18f);
        confirmStayBtn_.update(dt);
        confirmQuitBtn_.update(dt);
        return;
    }

    playBtn_.update(dt);
    learnBtn_.update(dt);
    settingsBtn_.update(dt);
    exitBtn_.update(dt);

    if (floraHappyTimer_ > 0.0f) {
        floraHappyTimer_ = std::max(0.0f, floraHappyTimer_ - dt);
    }

    messageCycleTimer_ -= dt;
    if (messageCycleTimer_ <= 0.0f) {
        messageIndex_ = (messageIndex_ + 1) % kWelcomeCount;
        messageCycleTimer_ = 4.5f;
    }
}

void MainMenuScreen::renderExitConfirmModal(Renderer& renderer) {
    auto& assets = engine_.assets();
    float ease = 1.0f - std::pow(1.0f - modalAnim_, 3.0f);
    float scale = 0.84f + 0.16f * ease;

    // Dimmed full-bleed backdrop
    renderer.drawRect(
            renderer.viewLeft(),
            renderer.viewTop(),
            renderer.viewWidth(),
            renderer.viewHeight(),
            Color::Black(0.62f * ease));

    // Floral card dialog container
    if (auto card = assets.getTexture("images/ui/floral_card.png")) {
        renderer.drawSprite(
                *card,
                kModalCenterX,
                kModalCenterY,
                kModalWidth * scale,
                kModalHeight * scale);
    }

    // Flora looking curious/friendly beside the confirmation question
    if (auto flora = assets.getTexture("images/characters/flora_wrong.png")) {
        float bob = std::sin(elapsed_ * 3.2f) * 4.0f;
        renderer.drawSprite(*flora, 430.0f, 308.0f + bob, 146.0f * scale, 146.0f * scale);
    }

    assets.font().drawText(
            renderer,
            "LEAVE GARDEN?",
            710.0f,
            274.0f,
            40.0f * scale,
            Color::BerryRed(),
            TextAlign::Center);

    assets.font().drawText(
            renderer,
            "Do you want to quit",
            710.0f,
            334.0f,
            27.0f * scale,
            Color::fromRGBA8(56, 148, 48),
            TextAlign::Center);

    assets.font().drawText(
            renderer,
            "Flora the Explorer?",
            710.0f,
            372.0f,
            27.0f * scale,
            Color::fromRGBA8(56, 148, 48),
            TextAlign::Center);

    confirmStayBtn_.render(renderer, assets);
    confirmQuitBtn_.render(renderer, assets);
}

void MainMenuScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    if (auto bg = assets.getTexture("images/backgrounds/bg_main_menu.png")) {
        renderer.drawBackground(*bg);
    }

    ui::drawAmbientGardenElements(renderer, assets, elapsed_);

    // Animated garden title logo
    float logoBob = std::sin(elapsed_ * 2.4f) * 7.0f;
    if (auto logo = assets.getTexture("images/ui/title_logo.png")) {
        renderer.drawSprite(*logo, 640.0f, 172.0f + logoBob, 600.0f, 200.0f);
    }

    // Swaying foreground decorative flowers on far right
    if (auto tulip = assets.getTexture("images/flowers/tulips.png")) {
        float sway = std::sin(elapsed_ * 2.6f) * 0.08f;
        renderer.drawSprite(*tulip, 1140.0f, 595.0f, 132.0f, 132.0f, sway);
    }

    // Companion Flora welcoming the child with expression & speech bubble
    bool isHappy = floraHappyTimer_ > 0.0f;
    const char* floraPath = isHappy
            ? "images/characters/flora_happy.png"
            : "images/characters/flora_standby.png";
    if (auto floraTex = assets.getTexture(floraPath)) {
        float bounce = isHappy
                ? std::abs(std::sin(elapsed_ * 9.0f)) * 18.0f
                : std::sin(elapsed_ * 2.8f) * 5.0f;
        float sway = isHappy ? std::sin(elapsed_ * 7.0f) * 0.06f : 0.0f;
        renderer.drawSprite(*floraTex, 205.0f, 540.0f - bounce, 236.0f, 236.0f, sway);
    }

    ui::drawSpeechBubble(
            renderer,
            assets,
            272.0f,
            364.0f,
            336.0f,
            116.0f,
            kWelcomeLine1[messageIndex_],
            kWelcomeLine2[messageIndex_],
            Color::fromRGBA8(46, 144, 42));

    // Primary sunflower buttons & clear labels
    playBtn_.render(renderer, assets);
    learnBtn_.render(renderer, assets);

    assets.font().drawText(renderer, "PLAY", 590.0f, 618.0f, 44.0f, Color::Gold(), TextAlign::Center);
    assets.font().drawText(renderer, "LEARN", 905.0f, 618.0f, 44.0f, Color::LeafGreen(), TextAlign::Center);

    // Top-corner Settings & Exit buttons
    settingsBtn_.render(renderer, assets);
    exitBtn_.render(renderer, assets);

    if (showExitConfirm_) {
        renderExitConfirmModal(renderer);
    }
}

bool MainMenuScreen::onBackPressed() {
    engine_.audio().playEffect(SoundEffect::ButtonTap);
    if (showExitConfirm_) {
        closeExitModal();
    } else {
        openExitModal();
    }
    return true;
}

} // namespace flora
