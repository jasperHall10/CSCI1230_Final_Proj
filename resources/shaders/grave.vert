#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
out vec2 texCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 worldPosition;
out vec3 worldNormal;
out vec3 localPosition;
out vec3 localNormal;

void main() {
    vec4 worldPos = model * vec4(position, 1.0);
    worldPosition = worldPos.xyz;
    localPosition = position;
    localNormal = normal;

    // transform normal into world coordinates
    mat3 normalMatrix = transpose(inverse(mat3(model)));
    worldNormal = normalize(normalMatrix * normal);

    // position on screen
    gl_Position = projection * view * worldPos;

    texCoord = uv;

}
