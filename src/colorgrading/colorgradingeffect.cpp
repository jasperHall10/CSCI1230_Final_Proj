#include "colorgradingeffect.h"
#include <vector>

// 32 steps per channel, so 32 x 32 x 32 colors
const int LUT_SIZE = 32;

void ColorGradingEffect::setPreset(ColorGradePreset preset) {
    // (m_lutTexture is 0 until the first LUT is built)
    if (m_lutTexture != 0 && preset == m_preset) {
        return;
    }
    m_preset = preset;
    setGrade(gradeForPreset(preset));
}

void ColorGradingEffect::setGrade(const ColorGrade &grade) {
    std::vector<float> lutData;
    m_grade = grade;
    lutData.reserve(LUT_SIZE * LUT_SIZE * LUT_SIZE * 3);

    for (int blueIndex = 0; blueIndex < LUT_SIZE; blueIndex++) {
        for (int greenIndex = 0; greenIndex < LUT_SIZE; greenIndex++) {
            for (int redIndex = 0; redIndex < LUT_SIZE; redIndex++) {
                glm::vec3 inputColor(redIndex   / float(LUT_SIZE - 1),
                                     greenIndex / float(LUT_SIZE - 1),
                                     blueIndex  / float(LUT_SIZE - 1));
                glm::vec3 gradedColor = applyColorGrade(inputColor, grade);

                lutData.push_back(gradedColor.r);
                lutData.push_back(gradedColor.g);
                lutData.push_back(gradedColor.b);
            }
        }
    }

    if (m_lutTexture == 0) {
        glGenTextures(1, &m_lutTexture);
    }
    glBindTexture(GL_TEXTURE_3D, m_lutTexture);

    // 16-bit floats instead of 8-bit, to avoid banding in dark gradients
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB16F, LUT_SIZE, LUT_SIZE, LUT_SIZE, 0,
                 GL_RGB, GL_FLOAT, lutData.data());

    // LINEAR lets the GPU blend between the 32 steps (trilinear filtering)
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_3D, 0);
}

void ColorGradingEffect::cleanup() {
    glDeleteTextures(1, &m_lutTexture);
    // deletes the shader program
    PostProcessEffect::cleanup();
}

void ColorGradingEffect::findExtraUniforms() {
    m_colorLutLocation = glGetUniformLocation(m_program, "colorLut");
    m_lutSizeLocation = glGetUniformLocation(m_program, "lutSize");
    m_vignetteStrengthLocation = glGetUniformLocation(m_program, "vignetteStrength");
    m_vignetteStartLocation = glGetUniformLocation(m_program, "vignetteStart");
    m_vignetteEndLocation = glGetUniformLocation(m_program, "vignetteEnd");
    m_vignetteColorLocation = glGetUniformLocation(m_program, "vignetteColor");


    // The LUT goes in texture slot 2 (0 is the input image, 1 is depth)
    glUseProgram(m_program);
    glUniform1i(m_colorLutLocation, 2);
    glUseProgram(0);
}

void ColorGradingEffect::sendExtraUniforms() const {
    glUniform1f(m_lutSizeLocation, float(LUT_SIZE));

    glUniform1f(m_vignetteStrengthLocation, m_grade.vignetteStrength);
    glUniform1f(m_vignetteStartLocation, m_grade.vignetteStart);
    glUniform1f(m_vignetteEndLocation, m_grade.vignetteEnd);
    glUniform3f(m_vignetteColorLocation,
                m_grade.vignetteColor.r, m_grade.vignetteColor.g, m_grade.vignetteColor.b);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_3D, m_lutTexture);
}

void ColorGradingEffect::unbindExtraTextures() const {
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_3D, 0);
}