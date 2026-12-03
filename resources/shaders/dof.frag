#version 330 core

in vec2 fragUV;
out vec4 fragColor;

uniform sampler2D colorTex;
uniform sampler2D depthTex;
uniform mat4 invProj;

uniform bool  enabled;
uniform float focus;
uniform float aperture;
uniform float maxBlur;
uniform int   numSamples;
uniform vec2  texelSize;

const float GOLDEN_ANGLE = 2.39996323;

float viewDepth(vec2 uv) {
    float d = texture(depthTex, uv).r;
    vec4 p = invProj * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    return -p.z / p.w;
}

float cocPixels(float z) {
    return clamp(aperture * abs(z - focus) / max(z, 1e-3), 0.0, 1.0) * maxBlur;
}

void main()
{
    vec3 center = texture(colorTex, fragUV).rgb;
    if (!enabled || aperture <= 0.0 || maxBlur <= 0.0) {
        fragColor = vec4(center, 1.0);
        return;
    }

    float zc = viewDepth(fragUV);
    float cc = cocPixels(zc);
    if (cc < 0.5) {
        fragColor = vec4(center, 1.0);
        return;
    }

    vec3 sum = center;
    float wsum = 1.0;
    for (int i = 0; i < numSamples; i++) {
        float r = sqrt((float(i) + 0.5) / float(numSamples)) * cc;
        float a = float(i) * GOLDEN_ANGLE;
        vec2 uv = fragUV + vec2(cos(a), sin(a)) * r * texelSize;

        float zs = viewDepth(uv);
        float cs = cocPixels(zs);
        if (zs > zc) cs = min(cs, cc);
        float w = smoothstep(r - 1.0, r + 1.0, cs);

        sum += texture(colorTex, uv).rgb * w;
        wsum += w;
    }

    fragColor = vec4(sum / wsum, 1.0);
}