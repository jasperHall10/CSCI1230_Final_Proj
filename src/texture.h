#ifndef TEXTURE_H
#define TEXTURE_H

#include <GL/glew.h>

class Texture
{
public:
    void glInit();
    void draw() const;
    void destroyGL();

private:
    GLuint m_fullscreen_vbo = 0, m_fullscreen_vao = 0;
};

#endif // TEXTURE_H