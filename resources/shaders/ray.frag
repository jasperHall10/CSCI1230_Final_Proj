#version 330 core

in vec2 fragUV;

uniform sampler2D occlusionTex;
uniform vec2 moonUV;
uniform float fade;

uniform int numSamples;
uniform float density;
uniform float weight;
uniform float decay;
uniform float exposure;

// Moon core (same shape as glow.frag), drawn here as the only pure-white part.
uniform float aspect;
uniform float coreRadius;
uniform float maxRayBrightness;   // rays are kept below this, so they never match the core

out vec4 fragColor;

// Cheap per-pixel random number in [0, 1).
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

void main(void)
{
    // Moon behind the camera or far off to the side: no rays.
    if (fade <= 0.0) {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    // One step of the march from this pixel toward the moon.
    vec2 stepUV = (moonUV - fragUV) * density / float(numSamples);

    // Start each pixel's march at a random fraction of a step, so neighbours sample
    // at different points: banding from the fixed sample spacing becomes fine noise.
    vec2 coord = fragUV + stepUV * (hash(gl_FragCoord.xy) - 1.0);
    float illumDecay = 1.0;
    float sum = 0.0;

    for (int i = 0; i < numSamples; i++) {
        coord += stepUV;

        // Treat samples past the screen edge as black, so clamp-to-edge
        // doesn't create false streaks from the border.
        float s = 0.0;
        if (all(greaterThanEqual(coord, vec2(0.0))) && all(lessThanEqual(coord, vec2(1.0)))) {
            s = texture(occlusionTex, coord).r;
        }

        sum += s * weight * illumDecay;
        illumDecay *= decay;
    }

    // Soft curve instead of a hard clamp: approaches 1 but never reaches it, so the
    // falloff near the moon keeps its gradient instead of flattening to white.
    float rays = (1.0 - exp(-sum * exposure)) * maxRayBrightness * fade;

    // Core: pure white inside coreRadius, hidden where a silhouette covers this pixel.
    vec2 d = fragUV - moonUV;
    d.x *= aspect;
    float core = 1.0 - smoothstep(coreRadius, coreRadius + 0.01, length(d));
    float visible = step(0.001, texture(occlusionTex, fragUV).r);

    fragColor = vec4(vec3(max(core * visible, rays)), 1.0);
}