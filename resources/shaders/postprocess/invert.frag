#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D inputTexture;

// black will become white, and any color will be opp in color wheel
void main() {
    vec3 inputColor = texture(inputTexture, uv).rgb;
    fragColor = vec4(1.0 - inputColor, 1.0);
}