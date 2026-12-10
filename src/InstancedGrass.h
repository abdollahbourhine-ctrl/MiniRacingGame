#pragma once
#include "Mesh.h"
#include "Shader.h"
#include "Track.h"
#include <glad/glad.h>
#include <glm/glm.hpp>

class InstancedGrass {
public:
    static constexpr int INSTANCE_COUNT = 1800;

    Mesh tuftMesh;
    GLuint instanceVBO = 0;
    Shader shader;

    bool init(const Track& track);
    void draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& viewPos,
              float time, const glm::vec3& lightDir, const glm::vec3& lightCol,
              const glm::vec3& ambientCol, bool enableFog, const glm::vec3& fogCol, float fogDensity) const;
    void destroy();
};
