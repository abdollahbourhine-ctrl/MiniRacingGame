#pragma once
#include "Shader.h"
#include <glad/glad.h>
#include <glm/glm.hpp>

class ShadowMap {
public:
    static constexpr int WIDTH = 2048;
    static constexpr int HEIGHT = 2048;

    GLuint fbo = 0;
    GLuint depthTex = 0;
    Shader shader;
    glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);

    bool init();
    void updateLightMatrix(const glm::vec3& lightDir);
    void beginPass();
    void endPass(int winW, int winH);
    void destroy();
};
