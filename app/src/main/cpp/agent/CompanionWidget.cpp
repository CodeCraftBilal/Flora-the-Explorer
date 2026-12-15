#include "agent/CompanionWidget.h"

#include <algorithm>
#include <cmath>

#include "assets/AssetManager.h"
#include "graphics/Renderer.h"
#include "ui/UIComponents.h"

namespace flora {

void CompanionWidget::render(
        Renderer& renderer,
        AssetManager& assets,
        const FloraAgentFSM& fsm,
        float cx,
        float cy,
        float size,
        bool showSpeechBubble) const {
    const AgentState state = fsm.currentState();
    const float t = fsm.stateElapsed();
    const auto& meta = fsm.metadata();

    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float rotation = 0.0f;
    Color bubbleTextColor = Color::fromRGBA8(46, 144, 42);

    switch (state) {
        case AgentState::Standby: {
            // Calm breathing & gentle idle bob
            offsetY = std::sin(t * 2.6f) * 4.0f;
            float breath = 0.02f * std::sin(t * 2.6f);
            scaleX = 1.0f - breath;
            scaleY = 1.0f + breath;
            bubbleTextColor = Color::fromRGBA8(54, 148, 46);
            break;
        }
        case AgentState::True: {
            // Immediate crisp pop + delighted nod
            float pop = std::sin(std::min(1.0f, t / 0.30f) * 3.1415926f);
            offsetY = -14.0f * pop;
            scaleX = 1.0f + 0.10f * pop;
            scaleY = 1.0f + 0.10f * pop;
            rotation = std::sin(t * 10.0f) * 0.06f;
            bubbleTextColor = Color::fromRGBA8(44, 162, 44);
            break;
        }
        case AgentState::Happy: {
            // Joyful rhythmic cheer bounce
            offsetY = -std::abs(std::sin(t * 9.5f)) * 18.0f;
            rotation = std::sin(t * 6.5f) * 0.08f;
            bubbleTextColor = Color::WarmOrange();
            break;
        }
        case AgentState::Wrong: {
            // Gentle surprised head-shake
            float decay = std::max(0.0f, 1.0f - t / 1.0f);
            offsetX = std::sin(t * 24.0f) * 9.0f * decay;
            rotation = -std::sin(t * 18.0f) * 0.07f * decay;
            bubbleTextColor = Color::fromRGBA8(218, 108, 22);
            break;
        }
        case AgentState::Upset: {
            // Rapid playful annoyed wiggle + puff squash
            float decay = std::max(0.25f, 1.0f - t / 1.55f);
            offsetX = std::sin(t * 36.0f) * 11.0f * decay;
            scaleX = 1.05f;
            scaleY = 0.95f;
            rotation = std::sin(t * 28.0f) * 0.09f * decay;
            bubbleTextColor = Color::BerryRed();
            break;
        }
        case AgentState::Lost: {
            // Gentle sad droop downward
            offsetY = 6.0f + std::sin(t * 2.4f) * 3.0f;
            scaleY = 0.96f;
            bubbleTextColor = Color::fromRGBA8(56, 128, 212);
            break;
        }
        case AgentState::Wins: {
            // Ecstatic cheering jump!
            offsetY = -std::abs(std::sin(t * 7.5f)) * 22.0f;
            rotation = std::sin(t * 7.5f) * 0.09f;
            scaleX = 1.04f;
            scaleY = 1.04f;
            bubbleTextColor = Color::fromRGBA8(232, 138, 16);
            break;
        }
    }

    if (auto sprite = assets.getTexture(meta.spritePath)) {
        renderer.drawSprite(
                *sprite,
                cx + offsetX,
                cy + offsetY,
                size * scaleX,
                size * scaleY,
                rotation);
    }

    // Speech bubble pops in on every reactive state (B-G) and gently during Standby opening
    bool displayBubble = showSpeechBubble &&
            (state != AgentState::Standby || t < 3.5f);
    if (displayBubble) {
        float popIn = std::min(1.0f, t / 0.18f);
        float bw = 310.0f * (0.75f + 0.25f * popIn);
        float bh = 104.0f * (0.75f + 0.25f * popIn);
        AgentSpeechLines msg = fsm.currentSpeech();
        ui::drawSpeechBubble(
                renderer,
                assets,
                cx + 76.0f,
                cy - size * 0.72f,
                bw,
                bh,
                msg.line1,
                msg.line2,
                bubbleTextColor);
    }
}

} // namespace flora
