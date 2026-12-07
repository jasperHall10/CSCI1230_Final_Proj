#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
out vec2 texCoord;

uniform mat4 model;

// instanced path stones: per-stone model matrix (locations 3-6) and tint
layout(location = 3) in mat4 instanceModel;
layout(location = 7) in vec3 instanceTint;
layout(location = 8) in vec2 instanceUVOffset;   // so stones don't all show the same texture patch
uniform bool useInstancing;
// color multiplier for non-instanced objects (1 for graves, brightness for ground)
uniform vec3 baseTint;
uniform mat4 view;
uniform mat4 projection;

out vec3 worldPosition;
out vec3 worldNormal;
out vec3 localPosition;
out vec3 localNormal;
out vec3 objectScale;
out vec3 tint;
out vec2 uvOffset;

void main() {
    mat4 M = useInstancing ? instanceModel : model;
    objectScale = vec3(length(M[0].xyz), length(M[1].xyz), length(M[2].xyz));
    tint = useInstancing ? instanceTint : baseTint;
    uvOffset = useInstancing ? instanceUVOffset : vec2(0.0);

    vec4 worldPos = M * vec4(position, 1.0);
    worldPosition = worldPos.xyz;
    localPosition = position;
    localNormal = normal;

    // transform normal into world coordinates
    mat3 normalMatrix = transpose(inverse(mat3(M)));
    worldNormal = normalize(normalMatrix * normal);

    // position on screen
    gl_Position = projection * view * worldPos;

    texCoord = uv;

}
