#pragma once
#include "Shader.h"
#include "Car.h"
#include <glad/glad.h>
#include <string>
#include <vector>

class HUD {
public:
    Shader shader;
    GLuint vao = 0;
    GLuint vbo = 0;
    std::vector<float> vertices;

    bool init();
    void clear();
    void addRect(float x, float y, float w, float h, float r, float g, float b, float a = 1.0f);
    void addText(const std::string& s, float x, float y, float px, float r, float g, float b, float a = 1.0f);
    float textWidth(const std::string& s, float px) const;

    void renderFrame(int winW, int winH, const Car& car, const std::string& camName,
                     const std::string& todName, const std::string& postName,
                     const std::string& selectedName, bool fogOn, bool shadowsOn,
                     bool lightsOn, bool gateOpen, float fps, bool paused);
    void destroy();
};
