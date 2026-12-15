#include "graphics/Shader.h"

#include <vector>
#include "AndroidOut.h"

namespace flora {

namespace {

constexpr const char* kVertexShaderSrc = R"(#version 300 es
layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;

uniform mat4 uProjection;

out vec2 vUV;
out vec4 vColor;

void main() {
    vUV = aUV;
    vColor = aColor;
    gl_Position = uProjection * vec4(aPosition, 0.0, 1.0);
}
)";

constexpr const char* kFragmentShaderSrc = R"(#version 300 es
precision mediump float;

in vec2 vUV;
in vec4 vColor;

uniform sampler2D uTexture;

out vec4 outColor;

void main() {
    vec4 texel = texture(uTexture, vUV);
    outColor = texel * vColor;
}
)";

} // namespace

GLuint SpriteShader::compileStage(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    if (!shader) return 0;

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        GLint len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
        if (len > 0) {
            std::vector<char> log(static_cast<size_t>(len));
            glGetShaderInfoLog(shader, len, nullptr, log.data());
            aout << "Shader compile error: " << log.data() << std::endl;
        }
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

std::unique_ptr<SpriteShader> SpriteShader::create() {
    GLuint vs = compileStage(GL_VERTEX_SHADER, kVertexShaderSrc);
    if (!vs) return nullptr;

    GLuint fs = compileStage(GL_FRAGMENT_SHADER, kFragmentShaderSrc);
    if (!fs) {
        glDeleteShader(vs);
        return nullptr;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLint len = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &len);
        if (len > 0) {
            std::vector<char> log(static_cast<size_t>(len));
            glGetProgramInfoLog(program, len, nullptr, log.data());
            aout << "Program link error: " << log.data() << std::endl;
        }
        glDeleteProgram(program);
        return nullptr;
    }

    GLint projLoc = glGetUniformLocation(program, "uProjection");
    GLint texLoc = glGetUniformLocation(program, "uTexture");

    glUseProgram(program);
    if (texLoc >= 0) {
        glUniform1i(texLoc, 0);
    }

    return std::unique_ptr<SpriteShader>(
            new SpriteShader(program, 0, 1, 2, projLoc, texLoc));
}

SpriteShader::~SpriteShader() {
    if (program_ != 0) {
        glDeleteProgram(program_);
        program_ = 0;
    }
}

void SpriteShader::use() const {
    glUseProgram(program_);
}

void SpriteShader::setProjectionMatrix(const float* matrix16) const {
    if (projLoc_ >= 0) {
        glUniformMatrix4fv(projLoc_, 1, GL_FALSE, matrix16);
    }
}

} // namespace flora
