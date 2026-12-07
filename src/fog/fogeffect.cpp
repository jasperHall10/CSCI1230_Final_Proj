#include "fogeffect.h"

void FogEffect::findExtraUniforms() {
    m_fogColorLocation = glGetUniformLocation(m_program, "fogColor");
    m_fogDensityLocation = glGetUniformLocation(m_program, "fogDensity");

    m_timeLocation = glGetUniformLocation(m_program, "time");
    m_inverseViewLocation = glGetUniformLocation(m_program, "inverseView");
    m_inverseProjectionLocation = glGetUniformLocation(m_program, "inverseProjection");
    m_windDirectionLocation = glGetUniformLocation(m_program, "windDirection");
    m_noiseScaleLocation = glGetUniformLocation(m_program, "fogNoiseScale");
    m_noiseStrengthLocation = glGetUniformLocation(m_program, "fogNoiseStrength");
}

void FogEffect::sendExtraUniforms() const {
    // at fogDistance, exp(-(density * distance)^2) = exp(-4),
    // so only about 2% of the scene shows through there
    float fogDensity = 2.f / m_settings.fogDistance;

    glUniform3f(m_fogColorLocation, m_settings.color.r, m_settings.color.g, m_settings.color.b);
    glUniform1f(m_fogDensityLocation, fogDensity);

    glUniform1f(m_timeLocation, m_settings.time);
    glUniformMatrix4fv(m_inverseViewLocation, 1, GL_FALSE, &m_settings.inverseView[0][0]);
    glUniformMatrix4fv(m_inverseProjectionLocation, 1, GL_FALSE, &m_settings.inverseProjection[0][0]);

    const glm::vec3 &wind = m_settings.windDirection;
    glUniform3f(m_windDirectionLocation, wind.x, wind.y, wind.z);
    glUniform1f(m_noiseScaleLocation, m_settings.noiseScale);
    glUniform1f(m_noiseStrengthLocation, m_settings.noiseStrength);
}