#include "framebuffer.h"

void FrameBuffer::create(int w, int h, GLenum colorFormat, Depth depthType) {
    GLint previous = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous);

    this->destroy();
    this->w = w;
    this->h = h;
    this->depthType = depthType;
    glGenTextures(1, &this->color);
    glBindTexture(GL_TEXTURE_2D, this->color);
    glTexImage2D(GL_TEXTURE_2D, 0, colorFormat, this->w, this->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (depthType == Depth::Renderbuffer) {
        glGenRenderbuffers(1, &this->depth);
        glBindRenderbuffer(GL_RENDERBUFFER, this->depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, this->w, this->h);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
    } else if (depthType == Depth::Texture) {
        glGenTextures(1, &this->depth);
        glBindTexture(GL_TEXTURE_2D, this->depth);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, this->w, this->h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glGenFramebuffers(1, &this->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, this->color, 0);
    if (depthType == Depth::Renderbuffer) {
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, this->depth);
    } else if (depthType == Depth::Texture) {
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, this->depth, 0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, previous);
}

void FrameBuffer::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);
    glViewport(0, 0, this->w, this->h);
}

void FrameBuffer::destroy() {
    glDeleteFramebuffers(1, &this->fbo);
    glDeleteTextures(1, &this->color);
    if (this->depthType == Depth::Renderbuffer) {
        glDeleteRenderbuffers(1, &this->depth);
    } else if (this->depthType == Depth::Texture) {
        glDeleteTextures(1, &this->depth);
    }
    this->fbo = this->color = this->depth = 0;
}