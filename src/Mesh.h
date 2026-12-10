#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

struct Material {
    GLuint diffuseMap = 0;
    GLuint specularMap = 0;
    glm::vec3 colorTint = glm::vec3(1.0f);
    glm::vec3 emissive = glm::vec3(0.0f);
    glm::vec2 texScale = glm::vec2(1.0f);
    float shininess = 32.0f;
    float alpha = 1.0f;
};

class Mesh {
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLsizei indexCount = 0;
    Material material;

    void upload(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    void draw() const;
    void destroy();

    // Primitive builders with normals and UVs
    static Mesh makeCube();
    static Mesh makeCylinder(int segments = 24);
    static Mesh makeCone(int segments = 20);
    static Mesh makeSphere(int stacks = 16, int slices = 24);
    static Mesh makeGrassTuft();
};
