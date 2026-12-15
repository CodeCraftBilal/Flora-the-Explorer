#ifndef FLORATHEEXPLORER_GRAPHICS_PARTICLESYSTEM_H
#define FLORATHEEXPLORER_GRAPHICS_PARTICLESYSTEM_H

#include <array>
#include <cstdint>
#include "graphics/Renderer.h"
#include "graphics/TextureAsset.h"
#include "graphics/Types.h"

namespace flora {

class ParticleSystem {
public:
    static constexpr size_t kMaxParticles = 160;

    ParticleSystem() = default;

    void clear();
    void emitBurst(float cx, float cy, int count, const Color& baseColor, float maxSpeed = 240.0f);
    void emitConfetti(float minX, float maxX, float topY, int count);

    void update(float dt);
    void render(Renderer& renderer, const TextureAsset& sparkleTex) const;

private:
    struct Particle {
        bool active = false;
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f;
        float vy = 0.0f;
        float gravity = 0.0f;
        float size = 24.0f;
        float rotation = 0.0f;
        float angularVel = 0.0f;
        float life = 0.0f;
        float maxLife = 1.0f;
        Color color = Color::White();
    };

    float nextRand01();

    std::array<Particle, kMaxParticles> pool_{};
    size_t cursor_ = 0;
    uint32_t rngState_ = 0x9E3779B9u;
};

} // namespace flora

#endif // FLORATHEEXPLORER_GRAPHICS_PARTICLESYSTEM_H
