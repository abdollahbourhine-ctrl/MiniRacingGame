#version 330 core

in vec3 vTexCoord;

uniform samplerCube uSkybox;
uniform vec3 uSkyTint;
uniform int uEnableFog;
uniform vec3 uFogColor;

out vec4 FragColor;

void main() {
    vec3 col = texture(uSkybox, vTexCoord).rgb * uSkyTint;
    if (uEnableFog != 0) {
        float horizon = clamp(1.0 - abs(normalize(vTexCoord).y) * 3.5, 0.0, 1.0);
        col = mix(col, uFogColor, horizon * 0.65);
    }
    FragColor = vec4(col, 1.0);
}
