#include "graphics/Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include "AndroidOut.h"

namespace flora {

Renderer::Renderer() {
    batchVertices_.reserve(kMaxBatchQuads * 4);
}

Renderer::~Renderer() {
    destroySurface();
}

bool Renderer::initSurface(ANativeWindow* window) {
    destroySurface();
    if (!window) {
        return false;
    }

    display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display_ == EGL_NO_DISPLAY || !eglInitialize(display_, nullptr, nullptr)) {
        aout << "Renderer: eglInitialize failed" << std::endl;
        display_ = EGL_NO_DISPLAY;
        return false;
    }

    constexpr EGLint configAttribs[] = {
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_RED_SIZE, 8,
            EGL_GREEN_SIZE, 8,
            EGL_BLUE_SIZE, 8,
            EGL_ALPHA_SIZE, 8,
            EGL_NONE
    };

    EGLint numConfigs = 0;
    if (!eglChooseConfig(display_, configAttribs, nullptr, 0, &numConfigs) || numConfigs <= 0) {
        aout << "Renderer: eglChooseConfig found 0 configs" << std::endl;
        destroySurface();
        return false;
    }

    std::vector<EGLConfig> configs(static_cast<size_t>(numConfigs));
    eglChooseConfig(display_, configAttribs, configs.data(), numConfigs, &numConfigs);

    EGLConfig chosenConfig = configs[0];
    for (EGLint i = 0; i < numConfigs; ++i) {
        EGLint r = 0, g = 0, b = 0, a = 0;
        if (eglGetConfigAttrib(display_, configs[i], EGL_RED_SIZE, &r) &&
            eglGetConfigAttrib(display_, configs[i], EGL_GREEN_SIZE, &g) &&
            eglGetConfigAttrib(display_, configs[i], EGL_BLUE_SIZE, &b) &&
            eglGetConfigAttrib(display_, configs[i], EGL_ALPHA_SIZE, &a)) {
            if (r == 8 && g == 8 && b == 8 && a >= 8) {
                chosenConfig = configs[i];
                break;
            }
        }
    }

    surface_ = eglCreateWindowSurface(display_, chosenConfig, window, nullptr);
    if (surface_ == EGL_NO_SURFACE) {
        aout << "Renderer: eglCreateWindowSurface failed" << std::endl;
        destroySurface();
        return false;
    }

    constexpr EGLint contextAttribs[] = {
            EGL_CONTEXT_CLIENT_VERSION, 3,
            EGL_NONE
    };
    context_ = eglCreateContext(display_, chosenConfig, EGL_NO_CONTEXT, contextAttribs);
    if (context_ == EGL_NO_CONTEXT) {
        aout << "Renderer: eglCreateContext failed" << std::endl;
        destroySurface();
        return false;
    }

    if (!eglMakeCurrent(display_, surface_, surface_, context_)) {
        aout << "Renderer: eglMakeCurrent failed" << std::endl;
        destroySurface();
        return false;
    }

    eglSwapInterval(display_, 1);

    shader_ = SpriteShader::create();
    if (!shader_) {
        aout << "Renderer: failed to create SpriteShader" << std::endl;
        destroySurface();
        return false;
    }

    whiteTex_ = TextureAsset::createSolidWhite();

    // Pre-build static index buffer for kMaxBatchQuads quads
    std::vector<uint16_t> indices(kMaxBatchQuads * 6);
    for (size_t q = 0; q < kMaxBatchQuads; ++q) {
        uint16_t base = static_cast<uint16_t>(q * 4);
        indices[q * 6 + 0] = base + 0;
        indices[q * 6 + 1] = base + 1;
        indices[q * 6 + 2] = base + 2;
        indices[q * 6 + 3] = base + 0;
        indices[q * 6 + 4] = base + 2;
        indices[q * 6 + 5] = base + 3;
    }

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(kMaxBatchQuads * 4 * sizeof(SpriteVertex)),
            nullptr,
            GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(indices.size() * sizeof(uint16_t)),
            indices.data(),
            GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                          reinterpret_cast<const void*>(offsetof(SpriteVertex, x)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                          reinterpret_cast<const void*>(offsetof(SpriteVertex, u)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                          reinterpret_cast<const void*>(offsetof(SpriteVertex, r)));

    glBindVertexArray(0);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    surfaceWidth_ = 0;
    surfaceHeight_ = 0;
    ready_ = true;
    updateViewportAndProjection();

    aout << "Renderer: initialized GLES 3.0 surface (" << surfaceWidth_ << "x" << surfaceHeight_ << ")" << std::endl;
    return true;
}

void Renderer::destroySurface() {
    ready_ = false;
    batchVertices_.clear();
    currentBatchTex_ = 0;

    if (display_ != EGL_NO_DISPLAY && context_ != EGL_NO_CONTEXT && surface_ != EGL_NO_SURFACE) {
        eglMakeCurrent(display_, surface_, surface_, context_);
        if (vao_ != 0) {
            glDeleteVertexArrays(1, &vao_);
            vao_ = 0;
        }
        if (vbo_ != 0) {
            glDeleteBuffers(1, &vbo_);
            vbo_ = 0;
        }
        if (ebo_ != 0) {
            glDeleteBuffers(1, &ebo_);
            ebo_ = 0;
        }
        whiteTex_.reset();
        shader_.reset();
    } else {
        vao_ = vbo_ = ebo_ = 0;
        whiteTex_.reset();
        shader_.reset();
    }

    if (display_ != EGL_NO_DISPLAY) {
        eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (context_ != EGL_NO_CONTEXT) {
            eglDestroyContext(display_, context_);
            context_ = EGL_NO_CONTEXT;
        }
        if (surface_ != EGL_NO_SURFACE) {
            eglDestroySurface(display_, surface_);
            surface_ = EGL_NO_SURFACE;
        }
        eglTerminate(display_);
        display_ = EGL_NO_DISPLAY;
    }
}

void Renderer::updateViewportAndProjection() {
    if (!ready_) return;

    EGLint w = 0;
    EGLint h = 0;
    eglQuerySurface(display_, surface_, EGL_WIDTH, &w);
    eglQuerySurface(display_, surface_, EGL_HEIGHT, &h);
    if (w <= 0 || h <= 0) return;

    if (w != surfaceWidth_ || h != surfaceHeight_) {
        surfaceWidth_ = w;
        surfaceHeight_ = h;
        glViewport(0, 0, w, h);

        float aspect = static_cast<float>(w) / static_cast<float>(h);
        constexpr float kDesignAspect = kDesignWidth / kDesignHeight;

        if (aspect >= kDesignAspect) {
            viewTop_ = 0.0f;
            viewBottom_ = kDesignHeight;
            float totalW = kDesignHeight * aspect;
            float marginX = (totalW - kDesignWidth) * 0.5f;
            viewLeft_ = -marginX;
            viewRight_ = kDesignWidth + marginX;
        } else {
            viewLeft_ = 0.0f;
            viewRight_ = kDesignWidth;
            float totalH = kDesignWidth / aspect;
            float marginY = (totalH - kDesignHeight) * 0.5f;
            viewTop_ = -marginY;
            viewBottom_ = kDesignHeight + marginY;
        }

        // Column-major orthographic matrix: left..right -> -1..+1, top..bottom -> +1..-1
        float l = viewLeft_;
        float r = viewRight_;
        float t = viewTop_;
        float b = viewBottom_;

        float ortho[16] = {
                2.0f / (r - l),  0.0f,            0.0f,  0.0f,
                0.0f,            2.0f / (t - b),  0.0f,  0.0f,
                0.0f,            0.0f,           -1.0f,  0.0f,
               -(r + l) / (r - l), -(t + b) / (t - b), 0.0f, 1.0f
        };

        shader_->use();
        shader_->setProjectionMatrix(ortho);
    }
}

bool Renderer::beginFrame(const Color& clearColor) {
    if (!ready_) return false;

    updateViewportAndProjection();
    if (surfaceWidth_ <= 0 || surfaceHeight_ <= 0) return false;

    glClearColor(clearColor.r, clearColor.g, clearColor.b, clearColor.a);
    glClear(GL_COLOR_BUFFER_BIT);

    shader_->use();
    glBindVertexArray(vao_);
    batchVertices_.clear();
    currentBatchTex_ = 0;
    return true;
}

void Renderer::flushBatch() {
    if (batchVertices_.empty() || currentBatchTex_ == 0) {
        batchVertices_.clear();
        return;
    }

    size_t quadCount = batchVertices_.size() / 4;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, currentBatchTex_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferSubData(
            GL_ARRAY_BUFFER,
            0,
            static_cast<GLsizeiptr>(batchVertices_.size() * sizeof(SpriteVertex)),
            batchVertices_.data());

    glDrawElements(
            GL_TRIANGLES,
            static_cast<GLsizei>(quadCount * 6),
            GL_UNSIGNED_SHORT,
            nullptr);

    batchVertices_.clear();
}

void Renderer::endFrame() {
    if (!ready_) return;

    flushBatch();
    glBindVertexArray(0);

    EGLBoolean swapped = eglSwapBuffers(display_, surface_);
    if (swapped != EGL_TRUE) {
        EGLint err = eglGetError();
        aout << "Renderer: eglSwapBuffers returned error " << err << std::endl;
    }
}

void Renderer::pushQuad(
        GLuint textureId,
        const SpriteVertex& v0,
        const SpriteVertex& v1,
        const SpriteVertex& v2,
        const SpriteVertex& v3) {
    if (textureId == 0) return;

    if (currentBatchTex_ != textureId || (batchVertices_.size() / 4) >= kMaxBatchQuads) {
        flushBatch();
        currentBatchTex_ = textureId;
    }

    batchVertices_.push_back(v0);
    batchVertices_.push_back(v1);
    batchVertices_.push_back(v2);
    batchVertices_.push_back(v3);
}

void Renderer::drawBackground(const TextureAsset& tex, const Color& tint) {
    float vw = viewWidth();
    float vh = viewHeight();
    float texW = static_cast<float>(std::max(1, tex.getWidth()));
    float texH = static_cast<float>(std::max(1, tex.getHeight()));

    float scale = std::max(vw / texW, vh / texH);
    float drawW = texW * scale;
    float drawH = texH * scale;
    float cx = (viewLeft_ + viewRight_) * 0.5f;
    float cy = (viewTop_ + viewBottom_) * 0.5f;

    drawSprite(tex, cx, cy, drawW, drawH, 0.0f, tint);
}

void Renderer::drawSprite(
        const TextureAsset& tex,
        float cx,
        float cy,
        float w,
        float h,
        float rotationRad,
        const Color& tint) {
    float hw = w * 0.5f;
    float hh = h * 0.5f;

    if (std::fabs(rotationRad) < 1e-4f) {
        SpriteVertex v0{cx - hw, cy - hh, 0.0f, 0.0f, tint.r, tint.g, tint.b, tint.a};
        SpriteVertex v1{cx + hw, cy - hh, 1.0f, 0.0f, tint.r, tint.g, tint.b, tint.a};
        SpriteVertex v2{cx + hw, cy + hh, 1.0f, 1.0f, tint.r, tint.g, tint.b, tint.a};
        SpriteVertex v3{cx - hw, cy + hh, 0.0f, 1.0f, tint.r, tint.g, tint.b, tint.a};
        pushQuad(tex.getTextureId(), v0, v1, v2, v3);
    } else {
        float c = std::cos(rotationRad);
        float s = std::sin(rotationRad);
        auto rot = [&](float lx, float ly, float u, float v) {
            return SpriteVertex{
                    cx + lx * c - ly * s,
                    cy + lx * s + ly * c,
                    u, v,
                    tint.r, tint.g, tint.b, tint.a
            };
        };
        pushQuad(
                tex.getTextureId(),
                rot(-hw, -hh, 0.0f, 0.0f),
                rot( hw, -hh, 1.0f, 0.0f),
                rot( hw,  hh, 1.0f, 1.0f),
                rot(-hw,  hh, 0.0f, 1.0f));
    }
}

void Renderer::drawSpriteUV(
        const TextureAsset& tex,
        float x,
        float y,
        float w,
        float h,
        float u0,
        float v0,
        float u1,
        float v1,
        const Color& tint) {
    SpriteVertex p0{x,     y,     u0, v0, tint.r, tint.g, tint.b, tint.a};
    SpriteVertex p1{x + w, y,     u1, v0, tint.r, tint.g, tint.b, tint.a};
    SpriteVertex p2{x + w, y + h, u1, v1, tint.r, tint.g, tint.b, tint.a};
    SpriteVertex p3{x,     y + h, u0, v1, tint.r, tint.g, tint.b, tint.a};
    pushQuad(tex.getTextureId(), p0, p1, p2, p3);
}

void Renderer::drawRect(float x, float y, float w, float h, const Color& color) {
    if (!whiteTex_) return;
    drawSpriteUV(*whiteTex_, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

Vec2 Renderer::screenToVirtual(float px, float py) const {
    if (surfaceWidth_ <= 0 || surfaceHeight_ <= 0) {
        return {px, py};
    }
    float nx = px / static_cast<float>(surfaceWidth_);
    float ny = py / static_cast<float>(surfaceHeight_);
    return {
            viewLeft_ + nx * (viewRight_ - viewLeft_),
            viewTop_ + ny * (viewBottom_ - viewTop_)
    };
}

} // namespace flora
