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

//bark bump mapping: shapeTexture (bark.png) is a grayscale height map, so the
//same texture drives the bumps. depth is in world units, like grave.frag
uniform bool useBump;
uniform float bumpDepth;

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

//lightning: 0..1 flash brightness, set every frame by Realtime::paintGL
uniform float lightningFlash;
const vec3 kFlashDir   = normalize(vec3(0.3, -1.0, 0.2));  // light travels down from the sky
const vec3 kFlashColor = vec3(0.75, 0.82, 1.0);            // cold blue-white

//tree texturing:
vec2 computeCylindricalUV(vec3 p) {
    float u = atan(p.z, p.x) / (2.0 * 3.14159265) + 0.5;
    float v = p.y + 0.5;
    return vec2(u, v);
}

// derivative of the cylinder UV with the u seam (atan wrap 1 -> 0) removed,
// otherwise pixels on the seam see a jump of 1 and get a garbage tangent
vec2 seamlessUVDerivative(vec2 d) {
    d.x -= round(d.x);
    return d;
}

// tilts the normal by the slope of the bark height map, measured across this
// pixel's footprint so it survives mipmapping at a distance
vec3 bumpedNormal(vec3 normal, vec3 position, vec2 uv) {
    vec2 duvdx = seamlessUVDerivative(dFdx(uv));
    vec2 duvdy = seamlessUVDerivative(dFdy(uv));

    vec2 texel = 1.0 / vec2(textureSize(shapeTexture, 0));
    vec2 sampleStep = max(abs(duvdx) + abs(duvdy), texel);

    float hLeft  = texture(shapeTexture, uv - vec2(sampleStep.x, 0.0)).r;
    float hRight = texture(shapeTexture, uv + vec2(sampleStep.x, 0.0)).r;
    float hDown  = texture(shapeTexture, uv - vec2(0.0, sampleStep.y)).r;
    float hUp    = texture(shapeTexture, uv + vec2(0.0, sampleStep.y)).r;
    float dU = (hRight - hLeft) / (2.0 * sampleStep.x);
    float dV = (hUp - hDown) / (2.0 * sampleStep.y);

    // world-space directions (and lengths) of one unit of U and V
    vec3 dpdx = dFdx(position);
    vec3 dpdy = dFdy(position);
    float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x;
    if (abs(det) < 1e-12) {
        return normal;
    }
    vec3 tangent   = (dpdx * duvdy.y - dpdy * duvdx.y) / det;
    vec3 bitangent = (dpdy * duvdx.x - dpdx * duvdy.x) / det;

    vec3 T = tangent - normal * dot(normal, tangent);
    vec3 B = bitangent - normal * dot(normal, bitangent);
    float lenT = length(T);
    float lenB = length(B);
    if (lenT < 1e-6 || lenB < 1e-6) {
        return normal;
    }

    // height-map slope per UV -> height per world unit, times the bump depth
    return normalize(normal - bumpDepth * (dU / lenT) * (T / lenT)
                            - bumpDepth * (dV / lenB) * (B / lenB));
}

void main() {
    // Resolve ambient and diffuse colors at the top of main()
    vec3 ambientColor = vec3(materialAmbientRed, materialAmbientGreen, materialAmbientBlue);
    vec3 diffuseColor = vec3(materialDiffuseRed, materialDiffuseGreen, materialDiffuseBlue);

    // surface normal, bumped for bark
    vec3 surfaceNormal = normalize(worldSpaceNormal);
    if (useTexture && useBump) {
        surfaceNormal = bumpedNormal(surfaceNormal, worldSpacePosition, computeCylindricalUV(localPos));
    }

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

        vec3 normalizedWorlNormal = surfaceNormal;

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

    // lightning: an even sky wash plus a directional part so shapes keep their form
    if (lightningFlash > 0.0) {
        float nDotF = max(dot(surfaceNormal, -kFlashDir), 0.0);
        outputIllumination += lightningFlash * kFlashColor * diffuseColor * (0.35 + 0.65 * nDotF);
    }

    fragColor = vec4(clamp(outputIllumination[0], 0.0, 1.0), clamp(outputIllumination[1], 0.0, 1.0), clamp(outputIllumination[2], 0.0, 1.0), 1.0);
}
