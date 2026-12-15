#ifndef FLORATHEEXPLORER_GRAPHICS_RENDERER_H
#define FLORATHEEXPLORER_GRAPHICS_RENDERER_H

#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/native_window.h>
#include <cstdint>
#include <memory>
#include <vector>

#include "graphics/Shader.h"
#include "graphics/TextureAsset.h"
#include "graphics/Types.h"

namespace flora {

struct SpriteVertex {
    float x;
    float y;
    float u;
    float v;
    float r;
    float g;
    float b;
    float a;
};

class Renderer {
public:
    static constexpr float kDesignWidth = 1280.0f;
    static constexpr float kDesignHeight = 720.0f;
    static constexpr size_t kMaxBatchQuads = 1024;

    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool initSurface(ANativeWindow* window);
    void destroySurface();
    bool isReady() const { return ready_; }

    bool beginFrame(const Color& clearColor = Color::fromRGBA8(116, 202, 255));
    void flushBatch();
    void endFrame();

    // Draw full-bleed aspect-cover background across the entire device viewport
    void drawBackground(const TextureAsset& tex, const Color& tint = Color::White());

    // Draw sprite centered at (cx, cy) with size (w, h) and optional rotation in radians
    void drawSprite(
            const TextureAsset& tex,
            float cx,
            float cy,
            float w,
            float h,
            float rotationRad = 0.0f,
            const Color& tint = Color::White());

    // Draw axis-aligned textured rectangle from top-left (x, y) with UV sub-region
    void drawSpriteUV(
            const TextureAsset& tex,
            float x,
            float y,
            float w,
            float h,
            float u0,
            float v0,
            float u1,
            float v1,
            const Color& tint = Color::White());

    // Draw solid colored rectangle from top-left (x, y)
    void drawRect(float x, float y, float w, float h, const Color& color);

    // Coordinate conversion & responsive viewport metrics
    Vec2 screenToVirtual(float px, float py) const;

    float viewLeft() const { return viewLeft_; }
    float viewRight() const { return viewRight_; }
    float viewTop() const { return viewTop_; }
    float viewBottom() const { return viewBottom_; }
    float viewWidth() const { return viewRight_ - viewLeft_; }
    float viewHeight() const { return viewBottom_ - viewTop_; }

    int32_t surfaceWidth() const { return surfaceWidth_; }
    int32_t surfaceHeight() const { return surfaceHeight_; }

private:
    void updateViewportAndProjection();
    void pushQuad(
            GLuint textureId,
            const SpriteVertex& v0,
            const SpriteVertex& v1,
            const SpriteVertex& v2,
            const SpriteVertex& v3);

    EGLDisplay display_ = EGL_NO_DISPLAY;
    EGLSurface surface_ = EGL_NO_SURFACE;
    EGLContext context_ = EGL_NO_CONTEXT;
    bool ready_ = false;

    int32_t surfaceWidth_ = 0;
    int32_t surfaceHeight_ = 0;

    float viewLeft_ = 0.0f;
    float viewRight_ = kDesignWidth;
    float viewTop_ = 0.0f;
    float viewBottom_ = kDesignHeight;

    std::unique_ptr<SpriteShader> shader_;
    std::shared_ptr<TextureAsset> whiteTex_;

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;

    GLuint currentBatchTex_ = 0;
    std::vector<SpriteVertex> batchVertices_;
};

} // namespace flora

#endif // FLORATHEEXPLORER_GRAPHICS_RENDERER_H
