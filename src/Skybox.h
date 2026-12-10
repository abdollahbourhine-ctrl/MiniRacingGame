#pragma once
#include "Shader.h"
#include <glad/glad.h>
#include <glm/glm.hpp>

class Skybox {
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint cubemapTex = 0;
    Shader shader;

    bool init();
    void draw(const glm::mat4& view, const glm::mat4& projection,
              const glm::vec3& skyTint, bool enableFog, const glm::vec3& fogColor) const;
    void destroy();
};
