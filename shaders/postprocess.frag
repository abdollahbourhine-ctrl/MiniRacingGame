#version 330 core

in vec2 vTexCoord;

uniform sampler2D uScreenTexture;
uniform int uMode; // 0 = Normal, 1 = Vignette + Warm, 2 = Grayscale, 3 = Edge Detection

out vec4 FragColor;

void main() {
    vec3 col = texture(uScreenTexture, vTexCoord).rgb;

    if (uMode == 1) {
        // Cinematic vignette + subtle contrast boost
        float dist = distance(vTexCoord, vec2(0.5));
        float vignette = smoothstep(0.85, 0.25, dist);
        col = pow(col, vec3(0.95)) * mix(0.45, 1.05, vignette);
    } else if (uMode == 2) {
        // Grayscale (luminance)
        float lum = dot(col, vec3(0.2126, 0.7152, 0.0722));
        col = vec3(lum);
    } else if (uMode == 3) {
        // 3x3 edge detection kernel
        const float offset = 1.0 / 450.0;
        vec2 offsets[9] = vec2[](
            vec2(-offset,  offset), vec2(0.0,  offset), vec2(offset,  offset),
            vec2(-offset,  0.0),    vec2(0.0,  0.0),    vec2(offset,  0.0),
            vec2(-offset, -offset), vec2(0.0, -offset), vec2(offset, -offset)
        );
        float kernel[9] = float[](
            -1, -1, -1,
            -1,  8, -1,
            -1, -1, -1
        );
        vec3 edge = vec3(0.0);
        for (int i = 0; i < 9; ++i) {
            edge += texture(uScreenTexture, vTexCoord + offsets[i]).rgb * kernel[i];
        }
        col = clamp(edge * 1.4 + col * 0.25, 0.0, 1.0);
    }

    FragColor = vec4(col, 1.0);
}
