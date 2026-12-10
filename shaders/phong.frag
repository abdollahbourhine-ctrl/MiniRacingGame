#version 330 core

#define MAX_POINT_LIGHTS 8
#define MAX_SPOT_LIGHTS 2

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    int enabled;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    int enabled;
};

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoord;
in vec4 vFragPosLightSpace;

uniform vec3 uViewPos;

// Material
uniform sampler2D uDiffuseMap;
uniform sampler2D uSpecularMap;
uniform int uUseDiffuseMap;
uniform int uUseSpecularMap;
uniform vec3 uColorTint;
uniform float uShininess;
uniform float uAlpha;
uniform vec3 uEmissive;

// Lights
uniform DirLight uDirLight;
uniform PointLight uPointLights[MAX_POINT_LIGHTS];
uniform int uNumPointLights;
uniform SpotLight uSpotLights[MAX_SPOT_LIGHTS];
uniform int uNumSpotLights;

// Shadows
uniform sampler2D uShadowMap;
uniform int uEnableShadows;

// Fog
uniform int uEnableFog;
uniform vec3 uFogColor;
uniform float uFogDensity;

out vec4 FragColor;

float calcShadow(vec4 fragPosLightSpace, vec3 norm, vec3 lightDir) {
    if (uEnableShadows == 0) return 0.0;
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    if (projCoords.z > 1.0 || projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0)
        return 0.0;

    float bias = max(0.004 * (1.0 - dot(norm, lightDir)), 0.0008);
    float shadow = 0.0;
    vec2 texelSize = 1.0 / vec2(textureSize(uShadowMap, 0));
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(uShadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (projCoords.z - bias) > pcfDepth ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

vec3 calcDirLight(DirLight light, vec3 norm, vec3 viewDir, vec3 diffCol, vec3 specCol) {
    vec3 lightDir = normalize(-light.direction);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), uShininess);

    float shadow = calcShadow(vFragPosLightSpace, norm, lightDir);
    vec3 ambient = light.ambient * diffCol;
    vec3 diffuse = light.diffuse * diff * diffCol;
    vec3 specular = light.specular * spec * specCol;
    return ambient + (1.0 - shadow) * (diffuse + specular);
}

vec3 calcPointLight(PointLight light, vec3 norm, vec3 fragPos, vec3 viewDir, vec3 diffCol, vec3 specCol) {
    if (light.enabled == 0) return vec3(0.0);
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), uShininess);

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient = light.ambient * diffCol;
    vec3 diffuse = light.diffuse * diff * diffCol;
    vec3 specular = light.specular * spec * specCol;
    return (ambient + diffuse + specular) * attenuation;
}

vec3 calcSpotLight(SpotLight light, vec3 norm, vec3 fragPos, vec3 viewDir, vec3 diffCol, vec3 specCol) {
    if (light.enabled == 0) return vec3(0.0);
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), uShininess);

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = max(light.cutOff - light.outerCutOff, 0.001);
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    vec3 ambient = light.ambient * diffCol;
    vec3 diffuse = light.diffuse * diff * diffCol;
    vec3 specular = light.specular * spec * specCol;
    return (ambient + diffuse + specular) * attenuation * intensity;
}

void main() {
    vec4 texDiff = (uUseDiffuseMap != 0) ? texture(uDiffuseMap, vTexCoord) : vec4(1.0);
    vec3 diffCol = texDiff.rgb * uColorTint;
    float alpha = texDiff.a * uAlpha;
    if (alpha < 0.02) discard;

    vec3 specCol = (uUseSpecularMap != 0) ? texture(uSpecularMap, vTexCoord).rgb : vec3(0.25);

    vec3 norm = normalize(vNormal);
    vec3 viewDir = normalize(uViewPos - vFragPos);

    vec3 result = calcDirLight(uDirLight, norm, viewDir, diffCol, specCol);
    for (int i = 0; i < uNumPointLights && i < MAX_POINT_LIGHTS; ++i) {
        result += calcPointLight(uPointLights[i], norm, vFragPos, viewDir, diffCol, specCol);
    }
    for (int i = 0; i < uNumSpotLights && i < MAX_SPOT_LIGHTS; ++i) {
        result += calcSpotLight(uSpotLights[i], norm, vFragPos, viewDir, diffCol, specCol);
    }
    result += uEmissive;

    if (uEnableFog != 0) {
        float dist = length(uViewPos - vFragPos);
        float fogFactor = clamp(exp(-pow(dist * uFogDensity, 2.0)), 0.0, 1.0);
        result = mix(uFogColor, result, fogFactor);
    }

    FragColor = vec4(result, alpha);
}
