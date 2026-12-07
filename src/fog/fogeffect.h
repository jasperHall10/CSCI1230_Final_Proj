#pragma once

#include <glm/glm.hpp>
#include "postprocess/postprocesseffect.h"


// everything that controls how the fog looks
struct FogSettings {
    glm::vec3 color = glm::vec3(0.08f, 0.10f, 0.14f);

    float fogDistance = 50.f;

    // moving fog: these three are updated every frame in paintGL
    float time = 0.f;
    glm::mat4 inverseView = glm::mat4(1.f);
    glm::mat4 inverseProjection = glm::mat4(1.f);

    // which way and how fast the fog drifts, in world units per second
    glm::vec3 windDirection = glm::vec3(2.0f, 0.f, 0.8f);
    // size of the fog patches: smaller number = bigger patches
    float noiseScale = 0.15f;
    // 0 = flat fog that doesn't move, 1 = big gaps where the fog clears
    float noiseStrength = 0.7f;
};

// fog feature: a post-processing effect that blends exponential squared fog
// into the image, based on each pixel's distance from the camera, with
// patches that drift through the world over time
class FogEffect : public PostProcessEffect
{
public:
    void setSettings(const FogSettings &settings) { m_settings = settings; }
    const FogSettings &getSettings() const { return m_settings; }

protected:
    void findExtraUniforms() override;
    void sendExtraUniforms() const override;

private:
    FogSettings m_settings;
    GLint m_fogColorLocation;
    GLint m_fogDensityLocation;

    GLint m_timeLocation;
    GLint m_inverseViewLocation;
    GLint m_inverseProjectionLocation;
    GLint m_windDirectionLocation;
    GLint m_noiseScaleLocation;
    GLint m_noiseStrengthLocation;
};