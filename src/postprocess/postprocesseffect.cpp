#include "postprocesseffect.h"
#include "utils/shaderloader.h"

void PostProcessEffect::initialize(const char *fragmentShaderPath) {
    // every effect shares the same vertex shader, which just passes the
    // screen rectangle and its texture coordinates through
    m_program = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess/screen.vert",
                                                  fragmentShaderPath);

    m_nearPlaneLocation = glGetUniformLocation(m_program, "nearPlane");
    m_farPlaneLocation  = glGetUniformLocation(m_program, "farPlane");
    m_texelSizeLocation = glGetUniformLocation(m_program, "texelSize");

    // the input image goes in texture slot 0 and the depth in slot 1
    glUseProgram(m_program);
    glUniform1i(glGetUniformLocation(m_program, "inputTexture"), 0);
    glUniform1i(glGetUniformLocation(m_program, "depthTexture"), 1);
    glUseProgram(0);

    findExtraUniforms();
}

void PostProcessEffect::cleanup() {
    glDeleteProgram(m_program);
}

void PostProcessEffect::bind(GLuint inputTexture, const FrameInfo &frameInfo) const {
    glUseProgram(m_program);

    glUniform1f(m_nearPlaneLocation, frameInfo.nearPlane);
    glUniform1f(m_farPlaneLocation, frameInfo.farPlane);

    // size of one pixel in texture coordinates, for effects that look at
    // neighboring pixels
    glUniform2f(m_texelSizeLocation, 1.f / frameInfo.width, 1.f / frameInfo.height);

    sendExtraUniforms();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, inputTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, frameInfo.depthTexture);
}

void PostProcessEffect::unbind() const {
    unbindExtraTextures();

    // put the texture slots back
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glUseProgram(0);
}
