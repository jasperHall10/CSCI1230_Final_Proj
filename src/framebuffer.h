#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <GL/glew.h>

enum class Depth { None, Renderbuffer, Texture };

class FrameBuffer
{
public:
    void create(int w, int h, GLenum colorFormat, Depth depth);
    void bind() const;
    void destroy();
    GLuint colorTex() const { return color; }
    GLuint depthTex() const {return depth; }
    GLuint self() const { return fbo; }
    int width() const { return w; }
    int height() const { return h; }

private:
    int w = 0, h = 0;
    GLuint fbo = 0, color = 0, depth = 0;
    Depth depthType = Depth::None;
};

#endif // FRAMEBUFFER_H
