#pragma once
#include <GL/glew.h>

// what every effect gets to know about the current frame
struct FrameInfo {
    GLuint depthTexture;
    float nearPlane;
    float farPlane;
    int width;
    int height;
};

class PostProcessEffect
{
public:
    virtual ~PostProcessEffect() = default;

    void initialize(const char *fragmentShaderPath);
    virtual void cleanup();

    void setEnabled(bool enabled) { m_enabled = enabled; }
    bool isEnabled() const { return m_enabled; }

    // turns on this effect's shader and gives it the input image and frame info
    // The pipeline draws the screen quad in between bind() and unbind()
    void bind(GLuint inputTexture, const FrameInfo &frameInfo) const;
    void unbind() const;

protected:
    virtual void findExtraUniforms() {}
    virtual void sendExtraUniforms() const {}

    // subclasses unbind their own textures
    virtual void unbindExtraTextures() const {}

    GLuint m_program = 0;

private:
    bool m_enabled = false;

    // uniforms every effect shader may use (unused ones are simply ignored)
    GLint m_nearPlaneLocation;
    GLint m_farPlaneLocation;
    GLint m_texelSizeLocation;
};
