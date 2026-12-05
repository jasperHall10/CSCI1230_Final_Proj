#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D inputTexture;
uniform sampler3D colorLut;
uniform float lutSize;

uniform vec2 texelSize;

uniform float vignetteStrength;
uniform float vignetteStart;
uniform float vignetteEnd;
uniform vec3 vignetteColor;

// how much vignette a pixel gets: 0 near the center, rising to 1
// toward the corners
float vignetteAmount() {

    vec2 fromCenter = uv - vec2(0.5);
    float aspectRatio = texelSize.y / texelSize.x;
    fromCenter.x = fromCenter.x * aspectRatio;
    float distanceFromCenter = length(fromCenter);

    // making a ramp from vignetteStart to vignetteEnd
    float progress = clamp((distanceFromCenter - vignetteStart) / (vignetteEnd - vignetteStart), 0.0, 1.0);
    return progress * progress * (3.0 - 2.0 * progress);
}

void main() {
    vec3 inputColor = texture(inputTexture, uv).rgb;

    // 1. Color grade: one lookup in the LUT
    vec3 lutCoordinate = inputColor * ((lutSize - 1.0) / lutSize) + 0.5 / lutSize;
    vec3 gradedColor = texture(colorLut, lutCoordinate).rgb;

    // 2. Vignette: blend toward the vignette color near the edges
    float vignette = vignetteAmount() * vignetteStrength;
    vec3 finalColor = gradedColor * (1.0 - vignette) + vignetteColor * vignette;

    fragColor = vec4(finalColor, 1.0);
}