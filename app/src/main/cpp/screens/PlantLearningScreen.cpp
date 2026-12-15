#include "screens/PlantLearningScreen.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

#include "core/GameEngine.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

namespace {
constexpr float kCardCenterX = 640.0f;
constexpr float kCardCenterY = 404.0f;
constexpr float kCardWidth = 740.0f;
constexpr float kCardHeight = 500.0f;
constexpr float kPlantCenterY = 302.0f;
constexpr float kSpellingY = 532.0f;
} // namespace

PlantLearningScreen::PlantLearningScreen(GameEngine& engine, PlantCategory category)
        : engine_(engine), category_(category) {
    categoryListBtn_.configure(
            Rect::fromCenter(86.0f, 78.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_list.png");

    homeBtn_.configure(
            Rect::fromCenter(1194.0f, 78.0f, 98.0f, 98.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_home.png");

    prevBtn_.configure(
            Rect::fromCenter(164.0f, 404.0f, 128.0f, 128.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_back.png");

    nextBtn_.configure(
            Rect::fromCenter(1116.0f, 404.0f, 128.0f, 128.0f),
            "images/ui/btn_circle_brown.png",
            "images/ui/icon_next.png");

    speakBtn_.configure(
            Rect::fromCenter(924.0f, 244.0f, 96.0f, 96.0f),
            "images/ui/btn_circle_blue.png",
            "images/ui/icon_speaker.png");
    speakBtn_.setPulse(true);
}

void PlantLearningScreen::onEnter() {
    elapsed_ = 0.0f;
    floraCheerTimer_ = 1.1f;
    engine_.state().setLearningCategory(category_);
    controller_.openCategory(category_, engine_.state().learningIndex());
    const auto& p = controller_.currentPlant();
    engine_.audio().playPronunciation(p.key, p.displayName);
}

void PlantLearningScreen::computeSpellingLayout(
        float& outStartX,
        float& outStepX,
        float& outFontSize,
        size_t& outLen) const {
    const char* spelling = controller_.currentPlant().spelling;
    outLen = std::min(std::strlen(spelling), LearningController::kMaxLetters);
    if (outLen == 0) {
        outStartX = kCardCenterX;
        outStepX = 48.0f;
        outFontSize = 54.0f;
        return;
    }

    float maxRowWidth = 620.0f;
    outStepX = std::min(62.0f, maxRowWidth / static_cast<float>(outLen));
    outFontSize = std::clamp(outStepX * 1.08f, 36.0f, 64.0f);
    float totalW = outStepX * static_cast<float>(outLen);
    outStartX = kCardCenterX - totalW * 0.5f + outStepX * 0.5f;
}

void PlantLearningScreen::handleInput(const InputManager& input) {
    if (categoryListBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::LearningCategory);
        return;
    }

    if (homeBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        engine_.screens().transitionTo(ScreenId::MainMenu);
        return;
    }

    if (prevBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        controller_.prevPlant();
        engine_.state().setLearningIndex(controller_.index());
        floraCheerTimer_ = 0.9f;
        engine_.particles().emitBurst(prevBtn_.bounds().centerX(), prevBtn_.bounds().centerY(), 12, Color::Gold());
        const auto& p = controller_.currentPlant();
        engine_.audio().playPronunciation(p.key, p.displayName);
        return;
    }

    if (nextBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::ButtonTap);
        controller_.nextPlant();
        engine_.state().setLearningIndex(controller_.index());
        floraCheerTimer_ = 0.9f;
        engine_.particles().emitBurst(nextBtn_.bounds().centerX(), nextBtn_.bounds().centerY(), 12, Color::Gold());
        const auto& p = controller_.currentPlant();
        engine_.audio().playPronunciation(p.key, p.displayName);
        return;
    }

    if (speakBtn_.handleInput(input)) {
        engine_.audio().playEffect(SoundEffect::CollectCorrect);
        controller_.triggerSpellOut();
        floraCheerTimer_ = 1.8f;
        engine_.particles().emitBurst(speakBtn_.bounds().centerX(), speakBtn_.bounds().centerY(), 16, Color::SkyBlue());
        const auto& p = controller_.currentPlant();
        engine_.audio().playPronunciation(p.key, p.speechText);
        return;
    }

    if (input.justPressed()) {
        Vec2 p = input.pressPos();

        // Tap on the plant illustration -> bounce, sparkle, pronounce name!
        const Rect plantHit = Rect::fromCenter(kCardCenterX, kPlantCenterY, 270.0f, 250.0f);
        if (plantHit.contains(p.x, p.y)) {
            engine_.audio().playEffect(SoundEffect::BubblePop);
            controller_.triggerPlantBounce();
            floraCheerTimer_ = 1.2f;
            const auto& plant = controller_.currentPlant();
            engine_.particles().emitBurst(p.x, p.y, 18, plant.accentColor);
            engine_.audio().playPronunciation(plant.key, plant.displayName);
            return;
        }

        // Tap on individual spelling letters -> bounce tile & pronounce letter!
        float startX = 0.0f;
        float stepX = 0.0f;
        float fontSize = 0.0f;
        size_t len = 0;
        computeSpellingLayout(startX, stepX, fontSize, len);

        for (size_t i = 0; i < len; ++i) {
            float lx = startX + static_cast<float>(i) * stepX;
            Rect tileHit = Rect::fromCenter(lx, kSpellingY, stepX * 0.96f, 84.0f);
            if (tileHit.contains(p.x, p.y)) {
                char letter = controller_.tapLetter(i);
                if (letter != '\0') {
                    engine_.audio().playEffect(SoundEffect::ButtonTap);
                    floraCheerTimer_ = 0.9f;
                    engine_.particles().emitBurst(lx, kSpellingY - 12.0f, 10, Color::Gold(), 170.0f);
                    char spoken[2] = {letter, '\0'};
                    engine_.audio().playPronunciation("", spoken);
                }
                return;
            }
        }

        // Tap on bottom page dots (0..9) for direct jumping between plants
        int total = controller_.totalInCategory();
        float dotStep = 44.0f;
        float dotStartX = kCardCenterX - (dotStep * static_cast<float>(total - 1)) * 0.5f;
        for (int i = 0; i < total; ++i) {
            float dx = dotStartX + static_cast<float>(i) * dotStep;
            Rect dotHit = Rect::fromCenter(dx, 682.0f, 38.0f, 44.0f);
            if (dotHit.contains(p.x, p.y) && i != controller_.index()) {
                engine_.audio().playEffect(SoundEffect::ButtonTap);
                controller_.openCategory(category_, i);
                engine_.state().setLearningIndex(controller_.index());
                floraCheerTimer_ = 0.9f;
                const auto& plant = controller_.currentPlant();
                engine_.audio().playPronunciation(plant.key, plant.displayName);
                return;
            }
        }
    }
}

void PlantLearningScreen::update(float dt) {
    elapsed_ += dt;
    controller_.update(dt);
    categoryListBtn_.update(dt);
    homeBtn_.update(dt);
    prevBtn_.update(dt);
    nextBtn_.update(dt);
    speakBtn_.update(dt);

    if (floraCheerTimer_ > 0.0f) {
        floraCheerTimer_ = std::max(0.0f, floraCheerTimer_ - dt);
    }
}

void PlantLearningScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();
    const PlantInfo& plant = controller_.currentPlant();

    if (auto bg = assets.getTexture("images/backgrounds/bg_farm_learn.png")) {
        renderer.drawBackground(*bg);
    }

    ui::drawAmbientGardenElements(renderer, assets, elapsed_);

    // Header showing category & plant position (1/10 .. 10/10)
    std::string headerText = (category_ == PlantCategory::Flowers)
            ? "FLOWER PLANTS  "
            : "FRUIT PLANTS  ";
    headerText += std::to_string(controller_.index() + 1);
    headerText += "/";
    headerText += std::to_string(controller_.totalInCategory());
    ui::drawWoodHeader(renderer, assets, 640.0f, 78.0f, 540.0f, 96.0f, headerText, 34.0f);

    categoryListBtn_.render(renderer, assets);
    homeBtn_.render(renderer, assets);

    // Central floral flashcard (inspired by Figure 8!)
    float cardScale = controller_.cardPopScale();
    if (auto card = assets.getTexture("images/ui/floral_card.png")) {
        renderer.drawSprite(*card, kCardCenterX, kCardCenterY, kCardWidth * cardScale, kCardHeight * cardScale);
    }

    // Large, vibrant plant illustration
    if (auto plantTex = assets.getTexture(plant.texturePath)) {
        float floatY = std::sin(elapsed_ * 2.7f) * 6.0f;
        float sway = std::sin(elapsed_ * 2.1f) * 0.04f;
        float pScale = cardScale * controller_.plantBounceScale();
        renderer.drawSprite(
                *plantTex,
                kCardCenterX,
                kPlantCenterY + floatY,
                248.0f * pScale,
                248.0f * pScale,
                sway);
    }

    // Friendly description line directly beneath the illustration
    assets.font().drawText(
            renderer,
            plant.friendlyHint,
            kCardCenterX,
            458.0f,
            26.0f * cardScale,
            Color::fromRGBA8(64, 148, 52),
            TextAlign::Center);

    // Interactive spelling tiles (tap any letter or speaker button!)
    float startX = 0.0f;
    float stepX = 0.0f;
    float fontSize = 0.0f;
    size_t len = 0;
    computeSpellingLayout(startX, stepX, fontSize, len);

    const char* spelling = plant.spelling;
    for (size_t i = 0; i < len; ++i) {
        char ch = spelling[i];
        float lx = startX + static_cast<float>(i) * stepX;
        float jumpY = controller_.letterJumpOffset(i);
        bool lit = controller_.isLetterHighlighted(i);

        if (ch != ' ') {
            if (ch != '-') {
                // Soft pastel underline pill behind each tappable letter
                Color tileBg = lit
                        ? Color::Gold(0.55f)
                        : Color::fromRGBA8(232, 245, 224, 0.90f);
                float tileW = stepX * 0.84f;
                float tileH = fontSize * 1.18f;
                renderer.drawRect(
                        lx - tileW * 0.5f,
                        kSpellingY + jumpY - tileH * 0.5f,
                        tileW,
                        tileH,
                        tileBg);
            }

            char glyph[2] = {ch, '\0'};
            Color glyphColor = lit ? Color::WarmOrange() : plant.accentColor;
            assets.font().drawText(
                    renderer,
                    glyph,
                    lx,
                    kSpellingY + jumpY,
                    fontSize * (lit ? 1.12f : 1.0f) * cardScale,
                    glyphColor,
                    TextAlign::Center);
        }
    }

    // Small helper cue beneath the spelling bar
    assets.font().drawText(
            renderer,
            "Tap letters or speaker to hear!",
            kCardCenterX,
            598.0f,
            22.0f,
            Color::fromRGBA8(116, 132, 118),
            TextAlign::Center);

    // Pronounce, Prev, Next controls
    speakBtn_.render(renderer, assets);
    prevBtn_.render(renderer, assets);
    nextBtn_.render(renderer, assets);

    // Companion Flora cheering in bottom-left corner
    bool cheering = floraCheerTimer_ > 0.0f;
    const char* floraTexPath = cheering
            ? "images/characters/flora_happy.png"
            : "images/characters/flora_standby.png";
    if (auto floraTex = assets.getTexture(floraTexPath)) {
        float bounce = cheering
                ? std::abs(std::sin(elapsed_ * 10.0f)) * 12.0f
                : std::sin(elapsed_ * 3.0f) * 4.0f;
        renderer.drawSprite(*floraTex, 134.0f, 610.0f - bounce, 174.0f, 174.0f);
    }

    // Bottom 10-dot progress indicator
    int total = controller_.totalInCategory();
    float dotStep = 44.0f;
    float dotStartX = kCardCenterX - (dotStep * static_cast<float>(total - 1)) * 0.5f;
    if (auto starGold = assets.getTexture("images/ui/star_gold.png")) {
        if (auto starDim = assets.getTexture("images/ui/star_empty.png")) {
            for (int i = 0; i < total; ++i) {
                float dx = dotStartX + static_cast<float>(i) * dotStep;
                bool active = (i == controller_.index());
                float sz = active ? 36.0f : 24.0f;
                renderer.drawSprite(active ? *starGold : *starDim, dx, 682.0f, sz, sz);
            }
        }
    }
}

bool PlantLearningScreen::onBackPressed() {
    engine_.screens().transitionTo(ScreenId::LearningCategory);
    return true;
}

} // namespace flora
