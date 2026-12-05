#include "colorgrade.h"

ColorGrade moonlightGrade() {
    ColorGrade grade;
    grade.whiteBalance = glm::vec3(0.85f, 0.95f, 1.15f);
    grade.saturation = 0.6f;
    grade.contrast = 1.15f;
    grade.blackPoint = 0.03f;
    grade.shadowTint = glm::vec3(-0.01f, 0.0f, 0.05f);
    grade.highlightTint = glm::vec3(0.0f, 0.02f, 0.04f);
    return grade;
}

//trying to make it darker than moonlight and push more blue
ColorGrade lonelyNightGrade() {
    ColorGrade grade;
    grade.whiteBalance = glm::vec3(0.78f, 0.92f, 1.22f);
    grade.saturation = 0.45f;
    grade.contrast = 1.3f;
    grade.blackPoint = 0.07f;
    grade.shadowTint = glm::vec3(-0.02f, 0.01f, 0.10f);
    grade.highlightTint = glm::vec3(-0.02f, 0.01f, 0.04f);

    grade.vignetteStrength = 0.8f;
    grade.vignetteStart = 0.3f;
    grade.vignetteEnd = 0.85f;
    grade.vignetteColor = glm::vec3(0.0f, 0.01f, 0.03f);
    return grade;
}

ColorGrade gradeForPreset(ColorGradePreset preset) {
    switch (preset) {
    case ColorGradePreset::MOONLIGHT:
        return moonlightGrade();
    case ColorGradePreset::LONELY_NIGHT:
        return lonelyNightGrade();
    default:
        return ColorGrade();
    }
}

glm::vec3 applyColorGrade(glm::vec3 color, const ColorGrade &grade) {
    // 1. white balance
    color = color * grade.whiteBalance;

    // 2. saturation: move each color toward or away from its own gray
    float brightness = glm::dot(color, glm::vec3(0.2126f, 0.7152f, 0.0722f));
    color = glm::vec3(brightness) + (color - glm::vec3(brightness)) * grade.saturation;

    // 3. contrast around middle gray
    color = (color - glm::vec3(0.5f)) * grade.contrast + glm::vec3(0.5f);

    // 4. make black colors darker
    color = (color - glm::vec3(grade.blackPoint)) / (1.f - grade.blackPoint);

    // 5. tingting shadows and highlights
    float shadowAmount = (1.f - brightness) * (1.f - brightness);
    float highlightAmount = brightness * brightness;
    color = color + grade.shadowTint * shadowAmount + grade.highlightTint * highlightAmount;

    // 6. clamp to keep it a valid color
    return glm::clamp(color, glm::vec3(0.f), glm::vec3(1.f));
}