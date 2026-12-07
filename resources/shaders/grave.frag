#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec3 localPosition;
in vec3 localNormal;

uniform mat4 model; // how obj was scaled rotated or translated in scene

out vec4 fragColor;

in vec2 texCoord;
uniform sampler2D stoneTexture;
uniform bool useStoneTexture;
// proj7 use imported UVs
uniform bool useObjUV;

uniform sampler2D stoneHeightTexture;
uniform bool useBumpMapping;
uniform float bumpStrength;


uniform vec3 cAmbient;
uniform vec3 cDiffuse;
uniform vec3 cSpecular;
uniform float shininess;

uniform float ka;
uniform float kd;
uniform float ks;

uniform vec3 cameraPos;

#define MAX_LIGHTS 8

struct Light {
    int type; // 0 point, 1 directional, 2 spot
    vec3 color;
    vec3 pos;
    vec3 dir;
    vec3 function; // attenuation coefficients
    float angle;
    float penumbra;
};

uniform int numLights;
uniform Light lights[MAX_LIGHTS];

// bump mapping for proj6

// samples neighboring pixels in grayscale height map, calculates height differences,
// uses those diff to get slope of "new" surface, calculates tangent and bitangents to tell us which directions correspond to U and V on the "real" surface
vec3 calculateBumpedNormal(vec3 normal, vec3 position, vec2 uv) {
    // get size of one pixel in the height map
    vec2 texel = 1.0 / vec2(textureSize(stoneHeightTexture, 0));

    // sample heights around the current pixel
    float hLeft  = texture(stoneHeightTexture, uv - vec2(texel.x, 0.0)).r;
    float hRight = texture(stoneHeightTexture, uv + vec2(texel.x, 0.0)).r;
    float hDown  = texture(stoneHeightTexture, uv - vec2(0.0, texel.y)).r;
    float hUp    = texture(stoneHeightTexture, uv + vec2(0.0, texel.y)).r;

    // calculate height differences
    float dU = (hRight - hLeft) * 0.5;
    float dV = (hUp - hDown) * 0.5;

    // find the directions of the texture's U and V axes
    vec3 dpdx = dFdx(position);
    vec3 dpdy = dFdy(position);
    vec2 duvdx = dFdx(uv);
    vec2 duvdy = dFdy(uv);

    float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x;

    if (abs(det) < 0.000000000001) {
        return normal;
    }

    vec3 tangent = (dpdx * duvdy.y - dpdy * duvdx.y) / det;
    vec3 bitangent = (dpdy * duvdx.x - dpdx * duvdy.x) / det;

    // keep tangent perp to normal
    vec3 T = tangent - normal * dot(normal, tangent);

    if (length(T) < 0.000001) {
        return normal;
    }

    T = normalize(T);

    float handedness = dot(cross(normal, T), bitangent) < 0.0 ? -1.0 : 1.0;
    vec3 B = handedness * normalize(cross(normal, T));

    // tilt the normal based on the height differences, normalize result to use it in existing light eqs
    return normalize(normal  - bumpStrength * dU * T - bumpStrength * dV * B);
}

// also proj6
vec2 getStoneUV() {
    // get the cube's actual dimensions from its model matrix
    vec3 objectScale = vec3(length(model[0].xyz), length(model[1].xyz), length(model[2].xyz));

    // determine which cube face we r on
    vec3 N = abs(normalize(localNormal));

    vec2 uv;
    vec2 faceSize;

    if (N.z > 0.5) {
        // front and back faces: X and Y
        uv = localPosition.xy;
        faceSize = objectScale.xy;
    }
    else if (N.x > 0.5) {
        // left and right faces: Z and Y
        uv = localPosition.zy;
        faceSize = objectScale.zy;
    }
    else {
        // top and bottom faces: X and Z
        uv = localPosition.xz;
        faceSize = objectScale.xz;
    }

    // repeat the texture based on the face's actual size, u can modify as necessary
    float tilesPerUnit = 0.25;

    return (uv + 0.5) * faceSize * tilesPerUnit;
}

void main() {
    vec3 N = normalize(worldNormal);

    //proj7 imported gravestones use their own uv coors
    // flip vertically otherwise it looks weird idk why i think qt does it differently than whoever made the obj
    vec2 stoneUV = useObjUV ? vec2(texCoord.x, 1.0 - texCoord.y) : getStoneUV();

    // modify normal when bump mapping on
    if (useBumpMapping) {
            N = calculateBumpedNormal(N, worldPosition, stoneUV);
        }

    vec3 V = normalize(cameraPos - worldPosition);

    // use our stone texture when enabled
       vec3 surfaceColor = cDiffuse;

       if (useStoneTexture) {
           surfaceColor = texture(stoneTexture, stoneUV).rgb;
       }

       vec3 finalColor = ka * (useStoneTexture ? surfaceColor : cAmbient);

    for (int i = 0; i < numLights; i++) {
            Light light = lights[i];

            vec3 L;
            float attenuation = 1.0;
            float intensity = 1.0;

            if (light.type == 1) {
                // directional light
                L = normalize(-light.dir);
            } else {
                // point or spotlight
                vec3 toLight = light.pos - worldPosition;
                float distanceToLight = length(toLight);
                L = normalize(toLight);

                // light gets weaker as distance increases
                float denominator =
                    light.function.x +
                    light.function.y * distanceToLight +
                    light.function.z * distanceToLight * distanceToLight;

                attenuation = min(1.0, 1.0 / max(denominator, 0.0001));

                if (light.type == 2) {
                    // spotlight: angle between spotlight direction and direction from light to surface
                    float theta = acos(clamp(dot(normalize(light.dir), -L),-1.0, 1.0));

                    float outerAngle = light.angle;
                    float innerAngle = outerAngle - light.penumbra;

                    if (theta > outerAngle) {
                        intensity = 0.0;
                    } else if (theta > innerAngle) {
                        // smooth fade at the spotlight edge
                        float t = (theta - innerAngle) / max(light.penumbra, 0.0001);

                        intensity = 1.0 - (3.0*t*t - 2.0*t*t*t);
                    }
                }
            }

            // diffuse
            float diffuseStrength = max(dot(N, L), 0.0);

            vec3 diffuse = kd * surfaceColor * light.color * diffuseStrength;

            // specular
            vec3 specular = vec3(0.0);

            if (diffuseStrength > 0.0) {
                vec3 R = reflect(-L, N);

                float specularStrength = 0.0;
                float base = max(dot(R, V), 0.0);

                if (shininess <= 0.0) {
                    specularStrength = base > 0.0 ? 1.0 : 0.0;
                } else {
                    specularStrength = pow(base, shininess);
                }

                specular = ks * cSpecular * light.color * specularStrength;
            }

            // add this light's contribution
            finalColor += attenuation * intensity * (diffuse + specular);
        }

        fragColor = vec4(clamp(finalColor, 0.0, 1.0), 1.0);
    }