#include "Mesh.h"
#include <cmath>

static constexpr float PI = 3.14159265358979f;

void Mesh::upload(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
    indexCount = static_cast<GLsizei>(indices.size());
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)), indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (const void*)offsetof(Vertex, pos));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (const void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (const void*)offsetof(Vertex, texCoord));

    glBindVertexArray(0);
}

void Mesh::draw() const {
    if (vao == 0 || indexCount == 0) return;
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Mesh::destroy() {
    if (ebo) { glDeleteBuffers(1, &ebo); ebo = 0; }
    if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
    if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
}

Mesh Mesh::makeCube() {
    std::vector<Vertex> v;
    std::vector<unsigned int> idx;
    struct Face { glm::vec3 n; glm::vec3 p[4]; };
    const Face faces[6] = {
        {{ 0,  0,  1}, {{-0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}}},
        {{ 0,  0, -1}, {{ 0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f}}},
        {{ 1,  0,  0}, {{ 0.5f, -0.5f,  0.5f}, { 0.5f, -0.5f, -0.5f}, { 0.5f,  0.5f, -0.5f}, { 0.5f,  0.5f,  0.5f}}},
        {{-1,  0,  0}, {{-0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f, -0.5f}}},
        {{ 0,  1,  0}, {{-0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f,  0.5f}, { 0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f}}},
        {{ 0, -1,  0}, {{-0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f, -0.5f}, { 0.5f, -0.5f,  0.5f}, {-0.5f, -0.5f,  0.5f}}},
    };
    const glm::vec2 uvs[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for (int f = 0; f < 6; ++f) {
        unsigned int base = static_cast<unsigned int>(v.size());
        for (int i = 0; i < 4; ++i) {
            v.push_back({faces[f].p[i], faces[f].n, uvs[i]});
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
    Mesh m;
    m.upload(v, idx);
    return m;
}

Mesh Mesh::makeCylinder(int segments) {
    std::vector<Vertex> v;
    std::vector<unsigned int> idx;

    // Side wall
    unsigned int sideBase = 0;
    for (int i = 0; i <= segments; ++i) {
        float u = static_cast<float>(i) / segments;
        float a = 2.0f * PI * u;
        float cx = std::cos(a), cz = std::sin(a);
        glm::vec3 n(cx, 0.0f, cz);
        v.push_back({{0.5f * cx, -0.5f, 0.5f * cz}, n, {u, 0.0f}});
        v.push_back({{0.5f * cx,  0.5f, 0.5f * cz}, n, {u, 1.0f}});
    }
    for (int i = 0; i < segments; ++i) {
        unsigned int b0 = sideBase + i * 2;
        unsigned int t0 = b0 + 1;
        unsigned int b1 = b0 + 2;
        unsigned int t1 = b0 + 3;
        idx.insert(idx.end(), {b0, t1, b1, b0, t0, t1});
    }

    // Bottom cap
    unsigned int botCenter = static_cast<unsigned int>(v.size());
    v.push_back({{0.0f, -0.5f, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; ++i) {
        float a = 2.0f * PI * i / segments;
        float cx = std::cos(a), cz = std::sin(a);
        v.push_back({{0.5f * cx, -0.5f, 0.5f * cz}, {0.0f, -1.0f, 0.0f}, {0.5f + 0.5f * cx, 0.5f + 0.5f * cz}});
    }
    for (int i = 0; i < segments; ++i) {
        idx.insert(idx.end(), {botCenter, botCenter + 1 + i, botCenter + 2 + i});
    }

    // Top cap
    unsigned int topCenter = static_cast<unsigned int>(v.size());
    v.push_back({{0.0f, 0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; ++i) {
        float a = 2.0f * PI * i / segments;
        float cx = std::cos(a), cz = std::sin(a);
        v.push_back({{0.5f * cx, 0.5f, 0.5f * cz}, {0.0f, 1.0f, 0.0f}, {0.5f + 0.5f * cx, 0.5f + 0.5f * cz}});
    }
    for (int i = 0; i < segments; ++i) {
        idx.insert(idx.end(), {topCenter, topCenter + 2 + i, topCenter + 1 + i});
    }

    Mesh m;
    m.upload(v, idx);
    return m;
}

Mesh Mesh::makeCone(int segments) {
    std::vector<Vertex> v;
    std::vector<unsigned int> idx;

    const float ny = 0.4472136f;
    const float nr = 0.8944272f;
    for (int i = 0; i <= segments; ++i) {
        float u = static_cast<float>(i) / segments;
        float a = 2.0f * PI * u;
        float cx = std::cos(a), cz = std::sin(a);
        glm::vec3 n = glm::normalize(glm::vec3(nr * cx, ny, nr * cz));
        v.push_back({{0.5f * cx, 0.0f, 0.5f * cz}, n, {u, 0.0f}});
        v.push_back({{0.0f, 1.0f, 0.0f}, n, {u, 1.0f}});
    }
    for (int i = 0; i < segments; ++i) {
        unsigned int b0 = i * 2;
        unsigned int a0 = b0 + 1;
        unsigned int b1 = b0 + 2;
        idx.insert(idx.end(), {b0, a0, b1});
    }

    unsigned int botCenter = static_cast<unsigned int>(v.size());
    v.push_back({{0.0f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; ++i) {
        float a = 2.0f * PI * i / segments;
        float cx = std::cos(a), cz = std::sin(a);
        v.push_back({{0.5f * cx, 0.0f, 0.5f * cz}, {0.0f, -1.0f, 0.0f}, {0.5f + 0.5f * cx, 0.5f + 0.5f * cz}});
    }
    for (int i = 0; i < segments; ++i) {
        idx.insert(idx.end(), {botCenter, botCenter + 1 + i, botCenter + 2 + i});
    }

    Mesh m;
    m.upload(v, idx);
    return m;
}

Mesh Mesh::makeSphere(int stacks, int slices) {
    std::vector<Vertex> v;
    std::vector<unsigned int> idx;

    for (int s = 0; s <= stacks; ++s) {
        float vs = static_cast<float>(s) / stacks;
        float phi = PI * vs;
        for (int k = 0; k <= slices; ++k) {
            float us = static_cast<float>(k) / slices;
            float theta = 2.0f * PI * us;
            glm::vec3 n(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
            v.push_back({n * 0.5f, glm::normalize(n), {us, 1.0f - vs}});
        }
    }
    for (int s = 0; s < stacks; ++s) {
        for (int k = 0; k < slices; ++k) {
            unsigned int a = s * (slices + 1) + k;
            unsigned int b = a + 1;
            unsigned int c = a + slices + 1;
            unsigned int d = c + 1;
            idx.insert(idx.end(), {a, c, b, b, c, d});
        }
    }

    Mesh m;
    m.upload(v, idx);
    return m;
}

Mesh Mesh::makeGrassTuft() {
    // Two crossed blades forming a 3D tuft (base y=0, tip y=1)
    std::vector<Vertex> v = {
        {{-0.14f, 0.0f,  0.00f}, {0.0f, 0.4f, 0.9f}, {0.0f, 0.0f}},
        {{ 0.14f, 0.0f,  0.00f}, {0.0f, 0.4f, 0.9f}, {1.0f, 0.0f}},
        {{ 0.00f, 1.0f,  0.03f}, {0.0f, 0.7f, 0.7f}, {0.5f, 1.0f}},

        {{ 0.00f, 0.0f, -0.14f}, {0.9f, 0.4f, 0.0f}, {0.0f, 0.0f}},
        {{ 0.00f, 0.0f,  0.14f}, {0.9f, 0.4f, 0.0f}, {1.0f, 0.0f}},
        {{-0.03f, 1.0f,  0.00f}, {0.7f, 0.7f, 0.0f}, {0.5f, 1.0f}},
    };
    std::vector<unsigned int> idx = {0, 1, 2, 3, 4, 5};
    Mesh m;
    m.upload(v, idx);
    return m;
}
