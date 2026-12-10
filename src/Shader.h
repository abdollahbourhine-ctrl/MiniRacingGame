#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

class Shader {
public:
    GLuint id = 0;

    Shader() = default;
    bool loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);
    void use() const;
    void destroy();

    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec2(const std::string& name, const glm::vec2& value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setMat3(const std::string& name, const glm::mat3& value) const;
    void setMat4(const std::string& name, const glm::mat4& value) const;

private:
    static std::string readFile(const std::string& path);
    static GLuint compile(GLenum type, const std::string& source, const std::string& debugName);
};
