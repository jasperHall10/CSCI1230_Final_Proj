#version 330 core

//in variables from the vertex shader
in vec3 worldSpacePosition;
in vec3 worldSpaceNormal;

//output fragment color variable
out vec4 fragColor;

//uniforms for global lighting data
uniform float globalAmbient;
uniform float globalDiffuse;
uniform float globalSpecular;

//uniforms for shape's materials
uniform float materialAmbientRed;
uniform float materialAmbientGreen;
uniform float materialAmbientBlue;

uniform float materialDiffuseRed;
uniform float materialDiffuseGreen;
uniform float materialDiffuseBlue;

uniform float materialSpecularRed;
uniform float materialSpecularGreen;
uniform float materialSpecularBlue;

uniform float shininess;

//tree texturing:
in vec3 localPos;

uniform sampler2D shapeTexture;
uniform bool useTexture;

//uniforms for lights
struct CustomSceneLightData {
    int type; // 0 = point, 1 = directional, 2 = spot

    vec3 color; // light color
    vec3 function; // Attenuation function

    vec3 pos; // Position with CTM applied (Not applicable to directional lights)
    vec3 dir; // Direction with CTM applied (Not applicable to point lights)

    float penumbra; // Only applicable to spot lights, in RADIANS
    float angle;    // Only applicable to spot lights, in RADIANS
};

uniform CustomSceneLightData lights[8];
uniform int numLights;

//uniform for camera position
uniform vec3 cameraPos;

//tree texturing:
vec2 computeCylindricalUV(vec3 p) {
    float u = atan(p.z, p.x) / (2.0 * 3.14159265) + 0.5;
    float v = p.y + 0.5;
    return vec2(u, v);
}

void main() {
    // Resolve ambient and diffuse colors at the top of main()
    vec3 ambientColor = vec3(materialAmbientRed, materialAmbientGreen, materialAmbientBlue);
    vec3 diffuseColor = vec3(materialDiffuseRed, materialDiffuseGreen, materialDiffuseBlue);

    if (useTexture) {
            vec3 texColor = texture(shapeTexture, computeCylindricalUV(localPos)).rgb;
            ambientColor *= texColor;
            diffuseColor *= texColor;
    }

    // initialize output illumination
    vec3 outputIllumination = vec3(0);

    //Use ambientColor instead of materialAmbientRed/Green/Blue
    outputIllumination = outputIllumination + globalAmbient * ambientColor;

    // loop through all the lights:
    for (int i = 0; i < numLights; ++i) {
        float fatt;
        vec3 Li;

        // if it is a directional light
        if (lights[i].type == 1) {
            fatt = 1.0;
            Li = -lights[i].dir;
        // if it is a point or spot light
        } else {
            float dist = length(lights[i].pos - worldSpacePosition);
            vec3 attFunction = lights[i].function;
            fatt = min(1.0, 1.0 / (attFunction[0] + dist * attFunction[1] + dist * dist * attFunction[2]));
            Li = normalize(lights[i].pos - worldSpacePosition);
        }

        vec3 lightColor;

        // if it is a spot light
        if (lights[i].type == 2) {
            float cosofAngle = clamp(dot(lights[i].dir, -Li), -1.0, 1.0);
            float x = acos(cosofAngle);

            float innerAngle = lights[i].angle - lights[i].penumbra;

            // if intersection point in inner cone
            if (x <= innerAngle) {
                lightColor = lights[i].color;
            // if intersection point in outer cone
            } else if (x > innerAngle && x <= lights[i].angle) {
                float falloff = -2.0 * pow(((x - innerAngle)/(lights[i].angle - innerAngle)), 3.0) +
                        3.0 * pow(((x - innerAngle)/(lights[i].angle - innerAngle)), 2.0);
                lightColor = lights[i].color * (1.0 - falloff);
            // if intersection point completely outside of cone
            } else if (x > lights[i].angle) {
                lightColor = vec3(0.0);
            }
        } else {
            lightColor = lights[i].color;
        }

        vec3 normalizedWorlNormal = normalize(worldSpaceNormal);

        //Use diffuseColor instead of materialDiffuseRed/Green/Blue
        float nDotL = max(dot(normalizedWorlNormal, Li), 0.0);
        outputIllumination = outputIllumination + fatt * lightColor * globalDiffuse * diffuseColor * nDotL;

        //compute specular component
        vec3 reflectedLight = reflect(-Li, normalizedWorlNormal);
        vec3 surfaceToCameraDir = normalize(cameraPos - worldSpacePosition);

        float dotProduct = clamp(dot(reflectedLight, surfaceToCameraDir), 0.0, 1.0);

        float specularExponential;
        // properly handle shininess exponent
        if (shininess == 0) {
            specularExponential = 1.0;
        } else if (dotProduct == 0){
            specularExponential = 0.0;
        } else {
            specularExponential = pow(dotProduct, shininess);
        }

        // add specular component
        outputIllumination = outputIllumination + vec3(fatt * lightColor[0] * globalSpecular * materialSpecularRed * specularExponential,
                                                       fatt * lightColor[1] * globalSpecular * materialSpecularGreen * specularExponential,
                                                       fatt * lightColor[2] * globalSpecular * materialSpecularBlue * specularExponential);
    }

    fragColor = vec4(clamp(outputIllumination[0], 0.0, 1.0), clamp(outputIllumination[1], 0.0, 1.0), clamp(outputIllumination[2], 0.0, 1.0), 1.0);
}
