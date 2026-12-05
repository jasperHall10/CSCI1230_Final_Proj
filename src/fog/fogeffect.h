#pragma once

#include <glm/glm.hpp>
#include "postprocess/postprocesseffect.h"


// everything that controls how the fog looks
struct FogSettings {
    glm::vec3 color = glm::vec3(0.08f, 0.10f, 0.14f);

    float fogDistance = 50.f;
};

// fog feature: a post-processing effect that blends exponential squared fog
// into the image, based on each pixel's distance from the camera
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
};