#ifndef FLORATHEEXPLORER_UI_UICOMPONENTS_H
#define FLORATHEEXPLORER_UI_UICOMPONENTS_H

#include <string>
#include <string_view>

#include "graphics/Types.h"

namespace flora {

class AssetManager;
class InputManager;
class Renderer;

class CartoonButton {
public:
    CartoonButton() = default;

    void configure(
            const Rect& bounds,
            std::string bgTexturePath,
            std::string iconTexturePath = "",
            std::string label = "",
            float labelSize = 32.0f,
            const Color& labelColor = Color::White());

    void setBounds(const Rect& bounds) { bounds_ = bounds; }
    const Rect& bounds() const { return bounds_; }

    void setLabel(std::string label) { label_ = std::move(label); }
    void setBgTexture(std::string path) { bgTexturePath_ = std::move(path); }
    void setIconTexture(std::string path) { iconTexturePath_ = std::move(path); }
    void setIconScale(float scale) { iconScale_ = scale; }
    void setLabelOffsetY(float offsetY) { labelOffsetY_ = offsetY; }
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool isEnabled() const { return enabled_; }
    void setPulse(bool pulse) { pulse_ = pulse; }

    // Returns true on the exact frame a valid tap finishes inside the button
    bool handleInput(const InputManager& input);
    void update(float dt);
    void render(Renderer& renderer, AssetManager& assets) const;

private:
    Rect bounds_{};
    std::string bgTexturePath_;
    std::string iconTexturePath_;
    std::string label_;
    float labelSize_ = 32.0f;
    Color labelColor_ = Color::White();

    float iconScale_ = 0.56f;
    float labelOffsetY_ = 0.0f;
    bool enabled_ = true;
    bool pulse_ = false;

    bool pressed_ = false;
    float currentScale_ = 1.0f;
    float animTime_ = 0.0f;
};

// Shared child-friendly decorative & HUD drawing helpers
namespace ui {

void drawAmbientGardenElements(Renderer& renderer, AssetManager& assets, float elapsed);

void drawSpeechBubble(
        Renderer& renderer,
        AssetManager& assets,
        float cx,
        float cy,
        float w,
        float h,
        std::string_view line1,
        std::string_view line2 = "",
        const Color& textColor = Color::fromRGBA8(54, 148, 42));

void drawWoodHeader(
        Renderer& renderer,
        AssetManager& assets,
        float cx,
        float cy,
        float w,
        float h,
        std::string_view title,
        float fontSize = 36.0f);

} // namespace ui

} // namespace flora

#endif // FLORATHEEXPLORER_UI_UICOMPONENTS_H
