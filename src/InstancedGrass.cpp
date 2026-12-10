#include "InstancedGrass.h"
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

static float hash01(unsigned int s) {
    s = (s ^ 61u) ^ (s >> 16);
    s *= 9u;
    s = s ^ (s >> 4);
    s *= 0x27d4eb2du;
    s = s ^ (s >> 15);
    return static_cast<float>(s & 0xFFFFu) / 65535.0f;
}

bool InstancedGrass::init(const Track& track) {
    if (!shader.loadFromFiles("shaders/instanced.vert", "shaders/instanced.frag")) {
        return false;
    }

    tuftMesh = Mesh::makeGrassTuft();

    std::vector<glm::mat4> matrices;
    matrices.reserve(INSTANCE_COUNT);

    unsigned int seed = 1337u;
    int tries = 0;
    while (static_cast<int>(matrices.size()) < INSTANCE_COUNT && tries < 25000) {
        ++tries;
        float x = (hash01(seed++) * 2.0f - 1.0f) * 68.0f;
        float z = (hash01(seed++) * 2.0f - 1.0f) * 48.0f;
        TrackNear n = track.nearestPoint(glm::vec2(x, z));
        if (n.dist < 7.0f) continue; // Keep off the road, kerbs, and walls

        float rot = hash01(seed++) * 6.28318f;
        float sc = 0.65f + hash01(seed++) * 0.75f;
        glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.0f, z));
        m = glm::rotate(m, rot, glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::scale(m, glm::vec3(sc, sc * 0.85f, sc));
        matrices.push_back(m);
    }

    glBindVertexArray(tuftMesh.vao);
    glGenBuffers(1, &instanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(matrices.size() * sizeof(glm::mat4)),
                 matrices.data(), GL_STATIC_DRAW);

    for (int i = 0; i < 4; ++i) {
        glEnableVertexAttribArray(3 + i);
        glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4),
                              (const void*)(sizeof(glm::vec4) * i));
        glVertexAttribDivisor(3 + i, 1);
    }
    glBindVertexArray(0);
    return true;
}

void InstancedGrass::draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& viewPos,
                          float time, const glm::vec3& lightDir, const glm::vec3& lightCol,
                          const glm::vec3& ambientCol, bool enableFog, const glm::vec3& fogCol, float fogDensity) const {
    shader.use();
    shader.setMat4("uView", view);
    shader.setMat4("uProjection", projection);
    shader.setFloat("uTime", time);
    shader.setVec3("uViewPos", viewPos);
    shader.setVec3("uLightDir", lightDir);
    shader.setVec3("uLightColor", lightCol);
    shader.setVec3("uAmbientColor", ambientCol);
    shader.setInt("uEnableFog", enableFog ? 1 : 0);
    shader.setVec3("uFogColor", fogCol);
    shader.setFloat("uFogDensity", fogDensity);

    glBindVertexArray(tuftMesh.vao);
    glDrawElementsInstanced(GL_TRIANGLES, tuftMesh.indexCount, GL_UNSIGNED_INT, nullptr, INSTANCE_COUNT);
    glBindVertexArray(0);
}

void InstancedGrass::destroy() {
    if (instanceVBO) { glDeleteBuffers(1, &instanceVBO); instanceVBO = 0; }
    tuftMesh.destroy();
    shader.destroy();
}
