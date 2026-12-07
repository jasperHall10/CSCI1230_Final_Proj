#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D inputTexture;
uniform sampler2D depthTexture;
uniform float nearPlane;
uniform float farPlane;

uniform vec3 fogColor;
uniform float fogDensity;

// moving fog
uniform float time;
uniform mat4 inverseView;
uniform mat4 inverseProjection;
uniform vec3 windDirection;
uniform float fogNoiseScale;
uniform float fogNoiseStrength;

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

// a random-looking number from 0 to 1 for each whole-number grid point
float randomAtGridPoint(vec3 gridPoint) {
    gridPoint = fract(gridPoint * 0.3183099 + 0.1);
    gridPoint = gridPoint * 17.0;
    return fract(gridPoint.x * gridPoint.y * gridPoint.z
                 * (gridPoint.x + gridPoint.y + gridPoint.z));
}

// smooth noise: blends the random values at the 8 grid corners around a point
float smoothNoise(vec3 position) {
    vec3 cell = floor(position);
    vec3 insideCell = fract(position);
    // ease the blend so there are no hard edges between cells
    vec3 blend = insideCell * insideCell * (3.0 - 2.0 * insideCell);

    float corner000 = randomAtGridPoint(cell + vec3(0.0, 0.0, 0.0));
    float corner100 = randomAtGridPoint(cell + vec3(1.0, 0.0, 0.0));
    float corner010 = randomAtGridPoint(cell + vec3(0.0, 1.0, 0.0));
    float corner110 = randomAtGridPoint(cell + vec3(1.0, 1.0, 0.0));
    float corner001 = randomAtGridPoint(cell + vec3(0.0, 0.0, 1.0));
    float corner101 = randomAtGridPoint(cell + vec3(1.0, 0.0, 1.0));
    float corner011 = randomAtGridPoint(cell + vec3(0.0, 1.0, 1.0));
    float corner111 = randomAtGridPoint(cell + vec3(1.0, 1.0, 1.0));

    // blend along x, then y, then z
    float lowYlowZ   = mix(corner000, corner100, blend.x);
    float highYlowZ  = mix(corner010, corner110, blend.x);
    float lowYhighZ  = mix(corner001, corner101, blend.x);
    float highYhighZ = mix(corner011, corner111, blend.x);
    float lowZ  = mix(lowYlowZ, highYlowZ, blend.y);
    float highZ = mix(lowYhighZ, highYhighZ, blend.y);
    return mix(lowZ, highZ, blend.z);
}

// stacks 3 layers of noise: big slow puffs plus smaller wisps that churn,
// all pushed along by the wind over time. Returns 0 to 1
float fogNoise(vec3 worldPosition) {
    vec3 noisePosition = (worldPosition - windDirection * time) * fogNoiseScale;
    float total = 0.0;
    float layerWeight = 0.5;
    for (int layer = 0; layer < 3; layer++) {
        total += layerWeight * smoothNoise(noisePosition);
        // next layer: smaller, shifted, and slowly rolling on its own
        noisePosition = noisePosition * 2.03 + vec3(1.7, 9.2, 3.1) + vec3(0.0, time * 0.15, 0.0);
        layerWeight *= 0.5;
    }
    // the weights add up to 0.875, so divide to get back to 0 to 1
    return total / 0.875;
}

// where this pixel is in the world, using its screen position and depth
vec3 worldPositionAt(vec2 screenPosition, float depth) {
    vec4 ndcPosition = vec4(screenPosition * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 viewPosition = inverseProjection * ndcPosition;
    viewPosition = viewPosition / viewPosition.w;
    return (inverseView * viewPosition).xyz;
}

// averages the noise at a few points between the camera and the surface.
// Only looks at the first 25 units, so nearby patches stay sharp instead of
// getting averaged away
float averageFogNoise(vec3 cameraPosition, vec3 surfacePosition) {
    vec3 towardSurface = surfacePosition - cameraPosition;
    float distanceToSurface = length(towardSurface);
    vec3 direction = towardSurface / max(distanceToSurface, 0.0001);
    float reach = min(distanceToSurface, 25.0);

    float total = 0.0;
    for (int sampleIndex = 1; sampleIndex <= 3; sampleIndex++) {
        float fraction = float(sampleIndex) / 3.0;
        total += fogNoise(cameraPosition + direction * reach * fraction);
    }
    return total / 3.0;
}

void main() {
    vec4 inputColor = texture(inputTexture, uv);
    float depth = texture(depthTexture, uv).r;

    vec3 cameraPosition = (inverseView * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
    vec3 surfacePosition = worldPositionAt(uv, depth);
    float noise = averageFogNoise(cameraPosition, surfacePosition);

    // stretch the noise into clear patches and clear gaps
    // (0 = gap, 1 = thick patch) instead of a flat in-between gray
    float mistPatch = smoothstep(0.4, 0.65, noise);

    // the drifting wisps are lighter than the fog, like mist catching moonlight,
    // so you can see them move against the dark scene
    vec3 mistColor = fogColor * 3.0 + vec3(0.04);

    // mist fades in over the first 8 units so it doesn't sit on the camera lens
    float distanceToSurface = length(surfacePosition - cameraPosition);
    float mistFadeIn = clamp(distanceToSurface / 8.0, 0.0, 1.0);
    float mistAmount = mistPatch * fogNoiseStrength * 0.5 * mistFadeIn;

    // regular fog first (same as before)
    vec3 baseColor;
    if (depth >= 0.999999) {
        // Estimate how bright the sky pixel is (moon + glow are bright, night sky is dark)
        float brightness = max(inputColor.r, max(inputColor.g, inputColor.b));
        float moonMask = smoothstep(0.25, 0.75, brightness); // tune thresholds to your moon's brightness

        // Sky fades into fogColor, while the moon punches through
        baseColor = fogColor * (1.0 - moonMask) + inputColor.rgb * moonMask;
    } else {
        // blend so that more fog color the less visible it is
        float visibility = fogVisibility(distanceFromCamera(depth));
        baseColor = inputColor.rgb * visibility + fogColor * (1.0 - visibility);
    }

    // then the moving mist on top, which also drifts across the moon like clouds
    vec3 finalColor = baseColor * (1.0 - mistAmount) + mistColor * mistAmount;
    fragColor = vec4(finalColor, 1.0);
}