#version 330 core

in vec2 fragUV;

uniform sampler2D sceneTex;   // texture unit 0
uniform sampler2D rayTex;     // texture unit 1: screen-space god rays
uniform vec3 moonColor;

out vec4 fragColor;

void main(void)
{
    vec3 scene = texture(sceneTex, fragUV).rgb;
    float rays = texture(rayTex, fragUV).r;

    fragColor = vec4(scene + rays * moonColor, 1.0);
}
