#ifndef DOF_H
#define DOF_H

#include <GL/glew.h>
// #include "camera.h"
#include "texture.h"
#include <glm/glm.hpp>

class DepthOfField
{
public:
    void glInit();
    void destroyGL();
    // void paint(const Camera &cam, const Texture &quad,
    //            GLuint colorTex, GLuint depthTex,
    //            GLuint destFBO, int w, int h) const;

    void paint(glm::mat4 projMat, const Texture &quad,
               GLuint colorTex, GLuint depthTex,
               GLuint destFBO, int w, int h) const;

private:
    GLuint m_shader = 0;
};


#endif // DOF_H
