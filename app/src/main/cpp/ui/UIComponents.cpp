#include "ui/UIComponents.h"

#include <algorithm>
#include <cmath>

#include "assets/AssetManager.h"
#include "graphics/Renderer.h"
#include "input/InputManager.h"

namespace flora {

void CartoonButton::configure(
        const Rect& bounds,
        std::string bgTexturePath,
        std::string iconTexturePath,
        std::string label,
        float labelSize,
        const Color& labelColor) {
    bounds_ = bounds;
    bgTexturePath_ = std::move(bgTexturePath);
    iconTexturePath_ = std::move(iconTexturePath);
    label_ = std::move(label);
    labelSize_ = labelSize;
    labelColor_ = labelColor;
    pressed_ = false;
    currentScale_ = 1.0f;
}

bool CartoonButton::handleInput(const InputManager& input) {
    if (!enabled_) {
        pressed_ = false;
        return false;
    }

    // Generous touch slop (+10 virtual px) for children aged 3-6
    const Rect hitRect{
            bounds_.x - 10.0f,
            bounds_.y - 10.0f,
            bounds_.w + 20.0f,
            bounds_.h + 20.0f
    };

    if (input.justPressed() && hitRect.contains(input.pressPos().x, input.pressPos().y)) {
        pressed_ = true;
    }

    if (pressed_ && !input.isPointerDown()) {
        pressed_ = false;
        if (input.justReleased() && hitRect.contains(input.releasePos().x, input.releasePos().y)) {
            return true;
        }
    }

    if (pressed_ && input.isPointerDown() && !hitRect.contains(input.pointerPos().x, input.pointerPos().y)) {
        pressed_ = false;
    }

    return false;
}

void CartoonButton::update(float dt) {
    animTime_ += dt;
    float targetScale = pressed_ ? 0.90f : 1.0f;
    if (!pressed_ && pulse_ && enabled_) {
        targetScale = 1.0f + 0.035f * std::sin(animTime_ * 3.8f);
    }
    float speed = std::min(1.0f, dt * 18.0f);
    currentScale_ += (targetScale - currentScale_) * speed;
}

void CartoonButton::render(Renderer& renderer, AssetManager& assets) const {
    float cx = bounds_.centerX();
    float cy = bounds_.centerY();
    float drawW = bounds_.w * currentScale_;
    float drawH = bounds_.h * currentScale_;
    Color tint = enabled_ ? Color::White() : Color::fromRGBA8(190, 190, 195, 0.85f);

    if (!bgTexturePath_.empty()) {
        if (auto bg = assets.getTexture(bgTexturePath_)) {
            renderer.drawSprite(*bg, cx, cy, drawW, drawH, 0.0f, tint);
        }
    }

    if (!iconTexturePath_.empty()) {
        if (auto icon = assets.getTexture(iconTexturePath_)) {
            float iconBase = std::min(drawW, drawH) * iconScale_;
            float iconY = label_.empty() ? cy : (cy - drawH * 0.06f);
            renderer.drawSprite(*icon, cx, iconY, iconBase, iconBase, 0.0f, tint);
        }
    }

    if (!label_.empty()) {
        float textY = cy + labelOffsetY_ * currentScale_;
        assets.font().drawText(
                renderer,
                label_,
                cx,
                textY,
                labelSize_ * currentScale_,
                enabled_ ? labelColor_ : Color::fromRGBA8(210, 210, 210),
                TextAlign::Center);
    }
}

namespace ui {

void drawAmbientGardenElements(Renderer& renderer, AssetManager& assets, float elapsed) {
    if (auto cloud = assets.getTexture("images/ui/cloud_puff.png")) {
        float c1 = std::fmod(150.0f + elapsed * 18.0f, 1560.0f) - 140.0f;
        float c2 = std::fmod(780.0f + elapsed * 12.0f, 1560.0f) - 140.0f;
        renderer.drawSprite(*cloud, c1, 95.0f, 210.0f, 105.0f, 0.0f, Color::White(0.88f));
        renderer.drawSprite(*cloud, c2, 135.0f, 170.0f, 85.0f, 0.0f, Color::White(0.82f));
    }

    if (auto bf = assets.getTexture("images/ui/butterfly.png")) {
        float bx = 940.0f + std::sin(elapsed * 0.9f) * 210.0f;
        float by = 225.0f + std::cos(elapsed * 1.9f) * 48.0f;
        float flap = 0.78f + 0.22f * std::sin(elapsed * 15.0f);
        float tilt = std::cos(elapsed * 0.9f) * 0.16f;
        renderer.drawSprite(*bf, bx, by, 68.0f * flap, 68.0f, tilt);
    }
}

void drawSpeechBubble(
        Renderer& renderer,
        AssetManager& assets,
        float cx,
        float cy,
        float w,
        float h,
        std::string_view line1,
        std::string_view line2,
        const Color& textColor) {
    if (auto bubble = assets.getTexture("images/ui/speech_bubble.png")) {
        renderer.drawSprite(*bubble, cx, cy, w, h);
    }

    float textCenterX = cx + w * 0.025f;
    if (line2.empty()) {
        assets.font().drawText(
                renderer,
                line1,
                textCenterX,
                cy - h * 0.07f,
                27.0f,
                textColor,
                TextAlign::Center);
    } else {
        assets.font().drawText(
                renderer,
                line1,
                textCenterX,
                cy - h * 0.20f,
                25.0f,
                textColor,
                TextAlign::Center);
        assets.font().drawText(
                renderer,
                line2,
                textCenterX,
                cy + h * 0.06f,
                25.0f,
                textColor,
                TextAlign::Center);
    }
}

void drawWoodHeader(
        Renderer& renderer,
        AssetManager& assets,
        float cx,
        float cy,
        float w,
        float h,
        std::string_view title,
        float fontSize) {
    if (auto banner = assets.getTexture("images/ui/wood_banner.png")) {
        renderer.drawSprite(*banner, cx, cy, w, h);
    }
    assets.font().drawText(
            renderer,
            title,
            cx,
            cy - 2.0f,
            fontSize,
            Color::Gold(),
            TextAlign::Center);
}

} // namespace ui

} // namespace flora
