#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D inputTexture;
uniform sampler2D depthTexture;
uniform float nearPlane;
uniform float farPlane;

uniform vec3 fogColor;
uniform float fogDensity;

// The depth texture stores depth squished by the projection matrix but need to
// undo that to get the real distance from the camera
float distanceFromCamera(float depth) {
    float ndcDepth = depth * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane)
         / (farPlane + nearPlane - ndcDepth * (farPlane - nearPlane));
}

// this is formula for exponential squared fog: clear close up but then thickens
// returns how much of the scene shows through: 1 is clear / 0 is fully opaque
float fogVisibility(float distanceToPixel) {
    float scaledDistance = fogDensity * distanceToPixel;
    return clamp(exp(-scaledDistance * scaledDistance), 0.0, 1.0);
}

void main() {
    vec4 inputColor = texture(inputTexture, uv);
    float depth = texture(depthTexture, uv).r;

    // in case nothing was drawn here (empty sky), it's just fog. This makes the
    // background match the fog color, so distant objects blend into it
    // if (depth >= 1.0) {
    //     fragColor = vec4(fogColor, 1.0);
    //     return;
    // }

    if (depth >= 0.999999) {
        // Estimate how bright the sky pixel is (moon + glow are bright, night sky is dark)
        float brightness = max(inputColor.r, max(inputColor.g, inputColor.b));
        float moonMask = smoothstep(0.25, 0.75, brightness); // tune thresholds to your moon's brightness

        // Sky fades into fogColor, while the moon punches through
        vec3 skyWithFog = mix(fogColor, inputColor.rgb, moonMask);
        fragColor = vec4(skyWithFog, 1.0);
        return;
    }

    // blend so that more fog color the less visible it is
    float visibility = fogVisibility(distanceFromCamera(depth));
    vec3 foggedColor = inputColor.rgb * visibility + fogColor * (1.0 - visibility);
    fragColor = vec4(foggedColor, 1.0);
}