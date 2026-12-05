#include "postprocesspipeline.h"
#include <iostream>

void PostProcessPipeline::initialize(int width, int height) {
    m_width = width;
    m_height = height;

    // screen rectangle w each vertex: position (x, y) then texture coordinate (u, v)
    std::vector<GLfloat> quadData = {
        // top left
        -1.f,  1.f, 0.f, 1.f,
        // bottom left
        -1.f, -1.f, 0.f, 0.f,
        // bottom right
        1.f, -1.f, 1.f, 0.f,

        // top left
        -1.f,  1.f, 0.f, 1.f,
        // bottom right
        1.f, -1.f, 1.f, 0.f,
        // top right
        1.f, 1.f, 1.f, 1.f
    };

    glGenBuffers(1, &m_quadVbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVbo);
    glBufferData(GL_ARRAY_BUFFER, quadData.size() * sizeof(GLfloat),
                 quadData.data(), GL_STATIC_DRAW);

    glGenVertexArrays(1, &m_quadVao);
    glBindVertexArray(m_quadVao);

    // position (location 0)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
                          reinterpret_cast<void*>(0));

    // texture coordinate (location 1)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
                          reinterpret_cast<void*>(2 * sizeof(GLfloat)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    createImages();

    m_copyEffect.initialize(":/resources/shaders/postprocess/copy.frag");
}

void PostProcessPipeline::resize(int width, int height) {
    if (width == m_width && height == m_height) {
        return;
    }
    m_width = width;
    m_height = height;

    // textures can't change size, so make new ones at the new size
    deleteImages();
    createImages();
}

void PostProcessPipeline::cleanup() {
    deleteImages();
    glDeleteBuffers(1, &m_quadVbo);
    glDeleteVertexArrays(1, &m_quadVao);
    m_copyEffect.cleanup();
}

void PostProcessPipeline::addEffect(PostProcessEffect *effect) {
    m_effects.push_back(effect);
}

void PostProcessPipeline::run(GLuint sceneColorTexture, const FrameInfo &frameInfo,
                              GLuint outputFramebuffer) const {
    GLboolean depthTestWasOn = glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_DEPTH_TEST);

    // count the effects that are turned on, so keep track of order
    int activeEffectCount = 0;
    for (const PostProcessEffect *effect : m_effects) {
        if (effect->isEnabled()) {
            activeEffectCount++;
        }
    }

    if (activeEffectCount == 0) {
        glBindFramebuffer(GL_FRAMEBUFFER, outputFramebuffer);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawEffect(m_copyEffect, sceneColorTexture, frameInfo);
    } else {
        GLuint inputTexture = sceneColorTexture;
        int spareImageIndex = 0;
        int drawnEffectCount = 0;

        for (const PostProcessEffect *effect : m_effects) {
            if (!effect->isEnabled()) {
                continue;
            }
            drawnEffectCount++;
            bool isLastEffect = (drawnEffectCount == activeEffectCount);

            if (isLastEffect) {
                // the last effect draws straight to the output
                glBindFramebuffer(GL_FRAMEBUFFER, outputFramebuffer);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                drawEffect(*effect, inputTexture, frameInfo);
            } else {
                // others draw into a spare image, which becomes the next input
                glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffers[spareImageIndex]);
                glClear(GL_COLOR_BUFFER_BIT);
                drawEffect(*effect, inputTexture, frameInfo);

                inputTexture = m_textures[spareImageIndex];
                // switch to the other spare image
                spareImageIndex = 1 - spareImageIndex;
            }
        }
    }

    if (depthTestWasOn) {
        glEnable(GL_DEPTH_TEST);
    }
}

void PostProcessPipeline::drawEffect(const PostProcessEffect &effect, GLuint inputTexture,
                                     const FrameInfo &frameInfo) const {
    effect.bind(inputTexture, frameInfo);
    glBindVertexArray(m_quadVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    effect.unbind();
}

void PostProcessPipeline::createImages() {
    // remember which framebuffer was bound, so it can put it back afterward
    GLint previousFramebuffer;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);

    glGenFramebuffers(2, m_framebuffers);
    glGenTextures(2, m_textures);

    for (int imageIndex = 0; imageIndex < 2; imageIndex++) {
        glBindTexture(GL_TEXTURE_2D, m_textures[imageIndex]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_width, m_height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffers[imageIndex]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                               m_textures[imageIndex], 0);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            std::cerr << "Post-processing image " << imageIndex << " is not complete!" << std::endl;
        }
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, previousFramebuffer);
}

void PostProcessPipeline::deleteImages() {
    glDeleteTextures(2, m_textures);
    glDeleteFramebuffers(2, m_framebuffers);
}