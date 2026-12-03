#version 330 core

in vec2 fragUV;

uniform vec2 moonUV;
uniform float aspect;
uniform float skyGlow;
uniform float coreRadius;
uniform float haloStrength;
uniform float haloFalloff;

out vec4 fragColor;

void main(void)
{
    vec2 d = fragUV - moonUV;
    d.x *= aspect;
    float dist = length(d);

    float core = 1.0 - smoothstep(coreRadius, coreRadius + 0.01, dist);
    float halo = haloStrength * exp(-dist * haloFalloff);
    float b = core + halo + skyGlow;

    fragColor = vec4(vec3(b), 1.0);
}
