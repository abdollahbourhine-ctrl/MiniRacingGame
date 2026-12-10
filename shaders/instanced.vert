#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in mat4 aInstanceMatrix;

uniform mat4 uView;
uniform mat4 uProjection;
uniform float uTime;

out vec3 vFragPos;
out vec3 vNormal;
out float vHeight;

void main() {
    vec3 pos = aPos;
    // Gentle wind sway proportional to blade height
    float phase = aInstanceMatrix[3][0] * 0.25 + aInstanceMatrix[3][2] * 0.25;
    pos.x += sin(uTime * 2.2 + phase) * 0.08 * pos.y;
    pos.z += cos(uTime * 1.7 + phase) * 0.05 * pos.y;

    vec4 worldPos = aInstanceMatrix * vec4(pos, 1.0);
    vFragPos = worldPos.xyz;
    vNormal = normalize(mat3(aInstanceMatrix) * aNormal);
    vHeight = clamp(aPos.y, 0.0, 1.0);
    gl_Position = uProjection * uView * worldPos;
}
