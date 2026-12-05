#pragma once

#include "postprocess/postprocesseffect.h"
#include "colorgrade.h"

// Color grading: a post-processing effect that creates a color grade into
// a 3D lookup table (LUT), then grades every pixel with a lookup
class ColorGradingEffect : public PostProcessEffect
{
public:
    // only rebuilds if the preset changed (needs OpenGL)
    void setPreset(ColorGradePreset preset);
    void setGrade(const ColorGrade &grade);
    void cleanup() override;

protected:
    void findExtraUniforms() override;
    void sendExtraUniforms() const override;
    void unbindExtraTextures() const override;

private:
    ColorGrade m_grade;
    ColorGradePreset m_preset = ColorGradePreset::OFF;
    GLuint m_lutTexture = 0;

    GLint m_colorLutLocation;
    GLint m_lutSizeLocation;
    GLint m_vignetteStrengthLocation;
    GLint m_vignetteStartLocation;
    GLint m_vignetteEndLocation;
    GLint m_vignetteColorLocation;
};