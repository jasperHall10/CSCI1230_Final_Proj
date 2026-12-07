#pragma once

#include <glm/glm.hpp>

//all preset options
enum class ColorGradePreset {
    OFF = 0,
    MOONLIGHT = 1,
    LONELY_NIGHT = 2
};

// The settings that make up one color grade
struct ColorGrade {
    // brightens everything before grading (1 is unchanged, higher is brighter)
    float exposure = 1.f;
    // the gray that contrast pushes away from; night scenes are mostly dark,
    // so a low pivot keeps contrast from crushing them to black
    float contrastPivot = 0.5f;
    // multiplies each channel (cooler = less red, more blue)
    glm::vec3 whiteBalance = glm::vec3(1.f);
    // 0 is no saturation, 1 is full
    float saturation = 1.f;
    // 1 is unchanged, higher pushes darks and lights apart
    float contrast = 1.f;
    // brightness
    float blackPoint = 0.f;
    // added to dark colors
    glm::vec3 shadowTint = glm::vec3(0.f);
    // added to bright colors
    glm::vec3 highlightTint = glm::vec3(0.f);

    // Vignette (currently done in the colorgrading shader, since it depends on screen position)
    // 0 is off, 1 fully covers the corners
    float vignetteStrength = 0.f;
    // distance from center where darkening begins
    float vignetteStart = 0.4f;
    // distance from center where it's strongest
    float vignetteEnd = 0.9f;
    // what the edges fade toward
    glm::vec3 vignetteColor = glm::vec3(0.f);
};

// moonlight: blue shadows, low saturation, deep blacks
ColorGrade moonlightGrade();

// lonelyNight: harsher darkness, and the edges closing in w vignette
ColorGrade lonelyNightGrade();

// The grade for a dropdown choice (off gives an unchanged colorgrade)
ColorGrade gradeForPreset(ColorGradePreset preset);

// Runs one color through every step of a grade
glm::vec3 applyColorGrade(glm::vec3 color, const ColorGrade &grade);