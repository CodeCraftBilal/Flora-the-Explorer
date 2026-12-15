#ifndef FLORATHEEXPLORER_GRAPHICS_SHADER_H
#define FLORATHEEXPLORER_GRAPHICS_SHADER_H

#include <GLES3/gl3.h>
#include <memory>
#include <string>

namespace flora {

class SpriteShader {
public:
    static std::unique_ptr<SpriteShader> create();

    ~SpriteShader();

    SpriteShader(const SpriteShader&) = delete;
    SpriteShader& operator=(const SpriteShader&) = delete;

    void use() const;
    void setProjectionMatrix(const float* matrix16) const;

    GLint positionLoc() const { return posLoc_; }
    GLint uvLoc() const { return uvLoc_; }
    GLint colorLoc() const { return colorLoc_; }

private:
    SpriteShader(GLuint program, GLint posLoc, GLint uvLoc, GLint colorLoc, GLint projLoc, GLint texLoc)
            : program_(program),
              posLoc_(posLoc),
              uvLoc_(uvLoc),
              colorLoc_(colorLoc),
              projLoc_(projLoc),
              texLoc_(texLoc) {}

    static GLuint compileStage(GLenum type, const char* source);

    GLuint program_ = 0;
    GLint posLoc_ = -1;
    GLint uvLoc_ = -1;
    GLint colorLoc_ = -1;
    GLint projLoc_ = -1;
    GLint texLoc_ = -1;
};

} // namespace flora

#endif // FLORATHEEXPLORER_GRAPHICS_SHADER_H
