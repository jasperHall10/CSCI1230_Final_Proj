#ifndef CREPUSCULAR_H
#define CREPUSCULAR_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <memory>
#include <vector>
// #include "camera.h"
// #include "shape.h"
#include "texture.h"
#include "framebuffer.h"
#include <functional>
// #include "utils/sceneparser.h"

class Crepuscular
{
public:
    // extra sky brightness added on top of settings.skyGlow (lightning flashes)
    float flashGlow = 0.f;

    void glInit();
    void resize(int w, int h);
    void destroyGL();
    // void paint(const Camera &cam, const RenderData &data,
    //            const std::vector<std::unique_ptr<Shape>> &shapes,
    //            const glm::vec3 &moonDir, const glm::vec3 &moonColor,
    //            const Texture &quad, GLuint sceneColorTex,
    //            GLuint destFBO, int w, int h);
    void paint(const glm::mat4 &view, const glm::mat4 &proj, const glm::vec3 &camLook,
               const std::function<void(GLuint)> &drawSilhouettes,
               const glm::vec3 &moonDir, const glm::vec3 &moonColor,
               const Texture &quad, GLuint sceneColorTex,
               GLuint destFBO, int w, int h);

private:
    GLuint m_glowShader = 0, m_silhShader = 0, m_rayShader  = 0, m_compShader = 0;
    FrameBuffer m_occlusion, m_rays;
    int m_raySamples = 100;
    float m_rayDensity = 1.0f;

    // bool moonScreenPos(const Camera &cam, const glm::vec3 &moonDir,
    //                    glm::vec2 &uv, float &fade) const;
    bool moonScreenPos(const glm::mat4 &view, const glm::mat4 &proj, const glm::vec3 &camLook,
                       const glm::vec3 &moonDir, glm::vec2 &uv, float &fade) const;


    // void paintOcclusion(const Camera &cam, const RenderData &data,
    //                     const std::vector<std::unique_ptr<Shape>> &shapes,
    //                     const Texture &quad, const glm::vec2 &moonUV, float aspect);
    void paintOcclusion(const glm::mat4 &view, const glm::mat4 &proj,
                        const std::function<void(GLuint)> &drawSilhouettes,
                        const Texture &quad, const glm::vec2 &moonUV, float aspect);

    void paintRays(const Texture &quad, const glm::vec2 &moonUV, float fade, float aspect);
    void paintComposite(const Texture &quad, GLuint sceneColorTex, const glm::vec3 &moonColor,
                        GLuint destFBO, int w, int h);
};

#endif // CREPUSCULAR_H