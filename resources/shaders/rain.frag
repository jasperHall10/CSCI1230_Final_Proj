#version 330 core
in vec2  uv;
in float brightness;
in float edgeFade;

//raindrop texture
uniform sampler2D rainTex;
out vec4 fragColor;

void main() {
    //index into the texture with the uv coordinates
    vec4 texel = texture(rainTex, uv);
    if (texel.a < 0.01) {
        discard;
    }

    //general transparency of 70%
    fragColor = vec4(texel.rgb, texel.a * brightness * edgeFade * 0.85);
}