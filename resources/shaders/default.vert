#version 330 core
layout(location = 0) in vec3 objectSpacePosition3d;
layout(location = 1) in vec3 objectSpaceNormal;

//output variables to be used by the fragment shader
out vec3 worldSpacePosition;
out vec3 worldSpaceNormal;

out vec3 localPos;

uniform mat4 shapeModelMatrix;
uniform mat3 inverseTransposeModelMatrix;

uniform mat4 vpMatrix;


void main() {
    localPos = objectSpacePosition3d;

    //transform object space position into world space with shape's model matrix
    vec4 worldPosition = shapeModelMatrix * vec4(objectSpacePosition3d, 1.0);
    worldSpacePosition = worldPosition.xyz;

    //transform object space surface normals into world space with shape's inverse transpose model matrix
    worldSpaceNormal = inverseTransposeModelMatrix * objectSpaceNormal;

    //send openGL position output
    gl_Position = vpMatrix * vec4(worldSpacePosition, 1.0);
}
