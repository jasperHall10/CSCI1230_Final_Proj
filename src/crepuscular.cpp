#include "crepuscular.h"

#include "utils/shaderloader.h"
#include "settings.h"

void Crepuscular::glInit() {
    this->m_glowShader = ShaderLoader::createShaderProgram(":/resources/shaders/tex.vert",
                                                           ":/resources/shaders/glow.frag");
    this->m_silhShader = ShaderLoader::createShaderProgram(":/resources/shaders/default.vert",
                                                           ":/resources/shaders/black.frag");
    this->m_rayShader = ShaderLoader::createShaderProgram(":/resources/shaders/tex.vert",
                                                          ":/resources/shaders/ray.frag");
    this->m_compShader = ShaderLoader::createShaderProgram(":/resources/shaders/tex.vert",
                                                           ":/resources/shaders/composite.frag");
}

void Crepuscular::resize(int w, int h) {
    this->m_occlusion.create(w/2, h/2, GL_RGBA, Depth::Renderbuffer);
    this->m_rays.create(w/2, h/2, GL_RGBA16F, Depth::None);
}

void Crepuscular::destroyGL() {
    glDeleteProgram(m_glowShader);
    m_glowShader = 0;
    glDeleteProgram(m_silhShader);
    m_silhShader = 0;
    glDeleteProgram(m_rayShader);
    m_rayShader = 0;
    glDeleteProgram(m_compShader);
    m_compShader = 0;
    this->m_occlusion.destroy();
    this->m_rays.destroy();
}

// void Crepuscular::paint(const Camera &cam, const RenderData &data,
//                         const std::vector<std::unique_ptr<Shape>> &shapes,
//                         const glm::vec3 &moonDir, const glm::vec3 &moonColor,
//                         const Texture &quad, GLuint sceneColorTex,
//                         GLuint destFBO, int w, int h) {
//     float aspect = float(w)/h;
//     float fade;
//     glm::vec2 uv;
//     if (settings.screenRaysEnabled && this->moonScreenPos(cam, moonDir, uv, fade)) {
//         this->paintOcclusion(cam, data, shapes, quad, uv, aspect);
//         this->paintRays(quad, uv, fade, aspect);
//     } else {
//         this->m_rays.bind();
//         glClearColor(0.f, 0.f, 0.f, 1.f);
//         glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
//     }
//     this->paintComposite(quad, sceneColorTex, moonColor, destFBO, w, h);

//     glBindTexture(GL_TEXTURE_2D, 0);
//     glActiveTexture(GL_TEXTURE1);
//     glBindTexture(GL_TEXTURE_2D, 0);
//     glActiveTexture(GL_TEXTURE0);
//     glBindTexture(GL_TEXTURE_2D, 0);
//     glUseProgram(0);
//     glEnable(GL_DEPTH_TEST);
// }

void Crepuscular::paint(const glm::mat4 &view, const glm::mat4 &proj, const glm::vec3 &camLook,
                        const std::function<void(GLuint)> &drawSilhouettes,
                        const glm::vec3 &moonDir, const glm::vec3 &moonColor,
                        const Texture &quad, GLuint sceneColorTex,
                        GLuint destFBO, int w, int h) {
    float aspect = float(w)/h;
    float fade;
    glm::vec2 uv;

    if (settings.screenRaysEnabled && this->moonScreenPos(view, proj, camLook, moonDir, uv, fade)) {
        this->paintOcclusion(view, proj, drawSilhouettes, quad, uv, aspect);
        this->paintRays(quad, uv, fade, aspect);
    } else {
        this->m_rays.bind();
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
    this->paintComposite(quad, sceneColorTex, moonColor, destFBO, w, h);

    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
}

// bool Crepuscular::moonScreenPos(const Camera &cam, const glm::vec3 &moonDir,
//                                 glm::vec2 &uv, float &fade) const {
//     glm::vec4 projMoon = cam.getProj() * cam.getView() * glm::vec4(-moonDir, 0);
//     if (projMoon.w <= 0) {
//         fade = 0;
//         return false;
//     }
//     uv = glm::vec2{projMoon.x, projMoon.y}/projMoon.w * 0.5f + .5f;
//     fade = glm::smoothstep(settings.rayFadeStart, settings.rayFadeEnd, glm::dot(cam.getLook(), -moonDir));
//     return true;
// }

bool Crepuscular::moonScreenPos(const glm::mat4 &view, const glm::mat4 &proj, const glm::vec3 &camLook,
                                const glm::vec3 &moonDir, glm::vec2 &uv, float &fade) const {
    glm::vec4 projMoon = proj * view * glm::vec4(-moonDir, 0);
    if (projMoon.w <= 0) {
        fade = 0;
        return false;
    }
    uv = glm::vec2{projMoon.x, projMoon.y}/projMoon.w * 0.5f + .5f;
    fade = glm::smoothstep(settings.rayFadeStart, settings.rayFadeEnd, glm::dot(camLook, -moonDir));
    return true;
}

// void Crepuscular::paintOcclusion(const Camera &cam, const RenderData &data,
//                                  const std::vector<std::unique_ptr<Shape>> &shapes,
//                                  const Texture &quad, const glm::vec2 &moonUV, float aspect) {
//     this->m_occlusion.bind();
//     glClearColor(0.f, 0.f, 0.f, 1.f);
//     glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

//     glDisable(GL_DEPTH_TEST);
//     glUseProgram(this->m_glowShader);
//     glUniform2f(glGetUniformLocation(this->m_glowShader, "moonUV"), moonUV.x, moonUV.y);
//     glUniform1f(glGetUniformLocation(this->m_glowShader, "aspect"), aspect);
//     glUniform1f(glGetUniformLocation(this->m_glowShader, "skyGlow"), settings.skyGlow);
//     glUniform1f(glGetUniformLocation(this->m_glowShader, "coreRadius"), settings.glowCoreRadius);
//     glUniform1f(glGetUniformLocation(this->m_glowShader, "haloStrength"), settings.glowHaloStrength);
//     glUniform1f(glGetUniformLocation(this->m_glowShader, "haloFalloff"), settings.glowHaloFalloff);

//     quad.draw();

//     glEnable(GL_DEPTH_TEST);
//     glUseProgram(m_silhShader);
//     glUniformMatrix4fv(glGetUniformLocation(this->m_silhShader, "view"), 1, GL_FALSE, &cam.getView()[0][0]);
//     glUniformMatrix4fv(glGetUniformLocation(this->m_silhShader, "proj"), 1, GL_FALSE, &cam.getProj()[0][0]);
//     GLint silhModelLoc = glGetUniformLocation(this->m_silhShader, "model");
//     for (const RenderShapeData &shp : data.shapes) {
//         glUniformMatrix4fv(silhModelLoc, 1, GL_FALSE, &shp.ctm[0][0]);
//         shapes[(int)shp.primitive.type]->draw();
//     }
// }

void Crepuscular::paintOcclusion(const glm::mat4 &view, const glm::mat4 &proj,
                                 const std::function<void(GLuint)> &drawSilhouettes,
                                 const Texture &quad, const glm::vec2 &moonUV, float aspect) {
    this->m_occlusion.bind();
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glDisable(GL_DEPTH_TEST);
    glUseProgram(this->m_glowShader);
    glUniform2f(glGetUniformLocation(this->m_glowShader, "moonUV"), moonUV.x, moonUV.y);
    glUniform1f(glGetUniformLocation(this->m_glowShader, "aspect"), aspect);
    glUniform1f(glGetUniformLocation(this->m_glowShader, "skyGlow"), settings.skyGlow + flashGlow);
    glUniform1f(glGetUniformLocation(this->m_glowShader, "coreRadius"), settings.glowCoreRadius);
    glUniform1f(glGetUniformLocation(this->m_glowShader, "haloStrength"), settings.glowHaloStrength);
    glUniform1f(glGetUniformLocation(this->m_glowShader, "haloFalloff"), settings.glowHaloFalloff);

    quad.draw();

    glEnable(GL_DEPTH_TEST);
    glUseProgram(m_silhShader);
    glm::mat4 vp = proj * view;
    glUniformMatrix4fv(glGetUniformLocation(m_silhShader, "vpMatrix"), 1, GL_FALSE, &vp[0][0]);
    drawSilhouettes(m_silhShader);
}


void Crepuscular::paintRays(const Texture &quad, const glm::vec2 &moonUV, float fade, float aspect) {
    this->m_rays.bind();
    glDisable(GL_DEPTH_TEST);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(this->m_rayShader);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, this->m_occlusion.colorTex());
    glUniform1i(glGetUniformLocation(this->m_rayShader, "occlusionTex"), 0);
    glUniform2f(glGetUniformLocation(this->m_rayShader, "moonUV"), moonUV.x, moonUV.y);
    glUniform1f(glGetUniformLocation(this->m_rayShader, "fade"), fade);
    glUniform1i(glGetUniformLocation(this->m_rayShader, "numSamples"), m_raySamples);
    glUniform1f(glGetUniformLocation(this->m_rayShader, "density"), m_rayDensity);
    glUniform1f(glGetUniformLocation(this->m_rayShader, "weight"), settings.rayWeight);
    glUniform1f(glGetUniformLocation(this->m_rayShader, "decay"), settings.rayDecay);
    glUniform1f(glGetUniformLocation(this->m_rayShader, "exposure"), settings.rayExposure);
    glUniform1f(glGetUniformLocation(this->m_rayShader, "aspect"), aspect);
    glUniform1f(glGetUniformLocation(this->m_rayShader, "coreRadius"), settings.glowCoreRadius);
    glUniform1f(glGetUniformLocation(this->m_rayShader, "maxRayBrightness"), settings.rayMaxBrightness);
    quad.draw();
}

void Crepuscular::paintComposite(const Texture &quad, GLuint sceneColorTex, const glm::vec3 &moonColor,
                                 GLuint destFBO, int w, int h) {
    glBindFramebuffer(GL_FRAMEBUFFER, destFBO);
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST);

    glUseProgram(this->m_compShader);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneColorTex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, this->m_rays.colorTex());
    glUniform1i(glGetUniformLocation(this->m_compShader, "sceneTex"), 0);
    glUniform1i(glGetUniformLocation(this->m_compShader, "rayTex"), 1);
    glUniform3fv(glGetUniformLocation(this->m_compShader, "moonColor"), 1, &moonColor[0]);
    quad.draw();
}
