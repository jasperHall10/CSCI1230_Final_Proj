#include "fogeffect.h"

void FogEffect::findExtraUniforms() {
    m_fogColorLocation   = glGetUniformLocation(m_program, "fogColor");
    m_fogDensityLocation = glGetUniformLocation(m_program, "fogDensity");
}

void FogEffect::sendExtraUniforms() const {
    // at fogDistance, exp(-(density * distance)^2) = exp(-4),
    // so only about 2% of the scene shows through there
    float fogDensity = 2.f / m_settings.fogDistance;

    glUniform3f(m_fogColorLocation, m_settings.color.r, m_settings.color.g, m_settings.color.b);
    glUniform1f(m_fogDensityLocation, fogDensity);
}