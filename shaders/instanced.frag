#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in float vHeight;

uniform vec3 uViewPos;
uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform vec3 uAmbientColor;
uniform int uEnableFog;
uniform vec3 uFogColor;
uniform float uFogDensity;

out vec4 FragColor;

void main() {
    vec3 baseColor = mix(vec3(0.10, 0.28, 0.09), vec3(0.24, 0.55, 0.16), vHeight);
    vec3 norm = normalize(vNormal);
    float diff = max(abs(dot(norm, normalize(-uLightDir))), 0.25);
    vec3 result = (uAmbientColor + uLightColor * diff * 0.85) * baseColor;

    if (uEnableFog != 0) {
        float dist = length(uViewPos - vFragPos);
        float fogFactor = clamp(exp(-pow(dist * uFogDensity, 2.0)), 0.0, 1.0);
        result = mix(uFogColor, result, fogFactor);
    }
    FragColor = vec4(result, 1.0);
}
