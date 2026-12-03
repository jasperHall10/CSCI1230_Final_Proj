#include "dof.h"
#include "settings.h"
#include "utils/shaderloader.h"
#include "camera.h"
#include <cmath>
#include <algorithm>

void DepthOfField::glInit() {
    this->m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/tex.vert",
                                                       ":/resources/shaders/dof.frag");
}

void DepthOfField::destroyGL() {
    glDeleteProgram(this->m_shader);
    this->m_shader = 0;
}

void DepthOfField::paint(glm::mat4 projMat, const Texture &quad,
                         GLuint colorTex, GLuint depthTex,
                         GLuint destFBO, int w, int h) const {
    glBindFramebuffer(GL_FRAMEBUFFER, destFBO);
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 invProj = glm::inverse(projMat);

    glUseProgram(this->m_shader);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, depthTex);
    glUniform1i(glGetUniformLocation(this->m_shader, "colorTex"), 0);
    glUniform1i(glGetUniformLocation(this->m_shader, "depthTex"), 1);
    glUniformMatrix4fv(glGetUniformLocation(this->m_shader, "invProj"), 1, GL_FALSE, &invProj[0][0]);
    glUniform1i(glGetUniformLocation(this->m_shader, "enabled"), settings.dofEnabled ? 1 : 0);
    glUniform1f(glGetUniformLocation(this->m_shader, "focus"), settings.dofFocus);
    glUniform1f(glGetUniformLocation(this->m_shader, "aperture"), settings.dofAperature);
    glUniform1f(glGetUniformLocation(this->m_shader, "maxBlur"), settings.dofMaxBlur);
    int dofSamples = std::clamp(int(std::round(5.f * settings.dofMaxBlur)), 8, 200);
    glUniform1i(glGetUniformLocation(this->m_shader, "numSamples"), dofSamples);
    glUniform2f(glGetUniformLocation(this->m_shader, "texelSize"), 1.f / w, 1.f / h);

    quad.draw();

    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
}