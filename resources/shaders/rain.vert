#version 330 core
//coord of one quad corner
layout(location = 0) in vec2 corner;
//seed (xyz position and variation w)
layout(location = 1) in vec4 seed;

uniform mat4  vpMatrix;
uniform vec3  cameraPos;
uniform float time;
uniform vec3  boxSize;
uniform float groundY;
uniform float fallSpeed;
uniform float streakLength;
uniform float streakWidth;

//output variables to be used by fragment shader
out vec2  uv;
out float brightness;
out float edgeFade;

void main() {
    //compute random speed factor (using random seed) interpolated between 80% and 120%
    float speedFactor = (0.8 * seed.w) + (1.2 * (1 - seed.w));
    //compute speed of raindrop
    float speed = fallSpeed * speedFactor;

    //computing the x/z of the raindrop in worldspace as a function of where the camera is
    vec2 cameraBoxOffsetXZ = cameraPos.xz / boxSize.xz;
    vec2 wrappedSeedXZ = fract(seed.xz - cameraBoxOffsetXZ);
    vec2 centeredOffsetXZ = (wrappedSeedXZ - 0.5) * boxSize.xz;
    vec2 worldXZ = cameraPos.xz + centeredOffsetXZ;

    //computing the y of the raindrop in worldspace as a function of where the camera is (with wrapping)
    float normalizedFallDistance = (speed * time) / boxSize.y;
    float cameraBoxOffsetY = cameraPos.y / boxSize.y;
    float wrappedSeedY = fract(seed.y - normalizedFallDistance - cameraBoxOffsetY);
    float centeredOffsetY = (wrappedSeedY - 0.5) * boxSize.y;
    float worldY = cameraPos.y + centeredOffsetY;

    //3D center position of the raindrop
    vec3 center = vec3(worldXZ.x, worldY, worldXZ.y);

    //fade near the window boundary so wrap-around jumps are invisible
    vec3 q = abs(center - cameraPos) / (0.5 * boxSize);
    float edge = max(q.x, max(q.y, q.z));
    edgeFade = 1.0 - smoothstep(0.75, 1.0, edge);

    //billboarding:
    vec3 toCam = cameraPos - center;
    //cross product between up vector and vector to camera
    //this rightVector then will be facing the camera
    vec3 rightVector = cross(vec3(0.0, 1.0, 0.0), toCam);

    //checking for NaNs
    if (length(rightVector) < 1e-4) {
        rightVector = vec3(1.0, 0.0, 0.0);
    } else {
        rightVector = normalize(rightVector);
    }

    //scaling the corner's position to its correct size
    vec3 cornerWorldPos = center
                      + rightVector * corner.x * streakWidth
                      + vec3(0.0, 1.0, 0.0) * corner.y * streakLength;

    //converting to correct world space
    gl_Position = vpMatrix * vec4(cornerWorldPos, 1.0);

    //converts corner which will be 2 floats [-0.5, 0.5] to 2 floats [0.0, 1.0]
    uv = corner + 0.5;
    //interpolates brightness of raindrop depending on random seed
    brightness = (0.5 * seed.w) + (1.0 * (1 - seed.w));

}