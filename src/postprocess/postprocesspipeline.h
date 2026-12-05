#pragma once
#include <GL/glew.h>

#include <vector>
#include "postprocesseffect.h"


// Post-Processing Pipeline: runs a series of image-space effects on the
// rendered scene and each turned-on effect reads the previous effect's output, and
// the last one draws to the screen

class PostProcessPipeline
{
public:
    void initialize(int width, int height);
    void resize(int width, int height);
    void cleanup();

    void addEffect(PostProcessEffect *effect);

    void run(GLuint sceneColorTexture, const FrameInfo &frameInfo,
             GLuint outputFramebuffer) const;

private:
    void createImages();
    void deleteImages();
    void drawEffect(const PostProcessEffect &effect, GLuint inputTexture,
                    const FrameInfo &frameInfo) const;

    // two triangles covering the screen, so a shader runs on every pixel
    GLuint m_quadVbo = 0;
    GLuint m_quadVao = 0;

    // two spare images when an effect can't read and write the same image, so
    // effects take turns drawing into these
    GLuint m_framebuffers[2];
    GLuint m_textures[2];
    int m_width = 0;
    int m_height = 0;

    std::vector<PostProcessEffect*> m_effects;
    PostProcessEffect m_copyEffect;
};