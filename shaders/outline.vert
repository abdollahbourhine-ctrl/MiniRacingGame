#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat3 uNormalMatrix;
uniform float uOutlineWidth;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vec3 worldNorm = normalize(uNormalMatrix * aNormal);
    worldPos.xyz += worldNorm * uOutlineWidth;
    gl_Position = uProjection * uView * worldPos;
}
