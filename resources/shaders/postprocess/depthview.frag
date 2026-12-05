#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D depthTexture;
uniform float nearPlane;
uniform float farPlane;

// undoes the projection's squish
float distanceFromCamera(float depth) {
    float ndcDepth = depth * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane)
         / (farPlane + nearPlane - ndcDepth * (farPlane - nearPlane));
}

// Shows the depth buffer: black at the camera, white at the far plane
void main() {
    float depth = texture(depthTexture, uv).r;
    float brightness = distanceFromCamera(depth) / farPlane;
    fragColor = vec4(vec3(brightness), 1.0);
}