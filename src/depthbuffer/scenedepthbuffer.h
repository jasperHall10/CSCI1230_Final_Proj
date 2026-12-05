#pragma once
#include <GL/glew.h>


// Depth Buffer: a framebuffer the scene draws into, so that its color
// and depth are saved as textures that post-processing shaders can read

class SceneDepthBuffer
{
public:
    void initialize(int width, int height);
    void resize(int width, int height);
    void bind() const;
    void cleanup();

    GLuint getColorTexture() const {
        return m_colorTexture;
    }

    GLuint getDepthTexture() const {
        return m_depthTexture;
    }

    int getWidth() const {
        return m_width;
    }

    int getHeight() const {
        return m_height;
    }

private:
    void createAttachments();
    void deleteAttachments();

    GLuint m_framebuffer = 0;
    GLuint m_colorTexture = 0;
    GLuint m_depthTexture = 0;
    int m_width = 0;
    int m_height = 0;
};

