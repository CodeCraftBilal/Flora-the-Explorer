#include "graphics/ParticleSystem.h"

#include <cmath>

namespace flora {

void ParticleSystem::clear() {
    for (auto& p : pool_) {
        p.active = false;
    }
}

float ParticleSystem::nextRand01() {
    rngState_ ^= rngState_ << 13;
    rngState_ ^= rngState_ >> 17;
    rngState_ ^= rngState_ << 5;
    return static_cast<float>(rngState_ & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

void ParticleSystem::emitBurst(float cx, float cy, int count, const Color& baseColor, float maxSpeed) {
    constexpr float kTwoPi = 6.2831853f;
    for (int i = 0; i < count; ++i) {
        Particle& p = pool_[cursor_];
        cursor_ = (cursor_ + 1) % kMaxParticles;

        float angle = nextRand01() * kTwoPi;
        float speed = (0.30f + 0.70f * nextRand01()) * maxSpeed;

        p.active = true;
        p.x = cx + (nextRand01() - 0.5f) * 18.0f;
        p.y = cy + (nextRand01() - 0.5f) * 18.0f;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed - 45.0f;
        p.gravity = 260.0f;
        p.size = 18.0f + nextRand01() * 22.0f;
        p.rotation = nextRand01() * kTwoPi;
        p.angularVel = (nextRand01() - 0.5f) * 8.0f;
        p.maxLife = 0.45f + nextRand01() * 0.40f;
        p.life = p.maxLife;
        p.color = baseColor;
    }
}

void ParticleSystem::emitConfetti(float minX, float maxX, float topY, int count) {
    static constexpr Color kPalette[6] = {
            Color::Gold(),
            Color::LeafGreen(),
            Color::SkyBlue(),
            Color::BerryRed(),
            Color::WarmOrange(),
            Color::fromRGBA8(224, 118, 255)
    };
    for (int i = 0; i < count; ++i) {
        Particle& p = pool_[cursor_];
        cursor_ = (cursor_ + 1) % kMaxParticles;

        p.active = true;
        p.x = minX + nextRand01() * (maxX - minX);
        p.y = topY - nextRand01() * 60.0f;
        p.vx = (nextRand01() - 0.5f) * 120.0f;
        p.vy = 110.0f + nextRand01() * 140.0f;
        p.gravity = 90.0f;
        p.size = 20.0f + nextRand01() * 18.0f;
        p.rotation = nextRand01() * 6.283f;
        p.angularVel = (nextRand01() - 0.5f) * 9.0f;
        p.maxLife = 2.4f + nextRand01() * 1.4f;
        p.life = p.maxLife;
        p.color = kPalette[static_cast<size_t>(i) % 6];
    }
}

void ParticleSystem::update(float dt) {
    for (auto& p : pool_) {
        if (!p.active) continue;
        p.life -= dt;
        if (p.life <= 0.0f) {
            p.active = false;
            continue;
        }
        p.vy += p.gravity * dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.rotation += p.angularVel * dt;
    }
}

void ParticleSystem::render(Renderer& renderer, const TextureAsset& sparkleTex) const {
    for (const auto& p : pool_) {
        if (!p.active) continue;
        float t = p.life / p.maxLife;
        float scale = 0.45f + 0.55f * t;
        renderer.drawSprite(
                sparkleTex,
                p.x,
                p.y,
                p.size * scale,
                p.size * scale,
                p.rotation,
                p.color.withAlpha(std::min(1.0f, t * 1.4f)));
    }
}

} // namespace flora
