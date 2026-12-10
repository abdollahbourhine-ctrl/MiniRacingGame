#pragma once
#include "Shader.h"
#include <glad/glad.h>
#include <string>

class PostProcessor {
public:
    GLuint fbo = 0;
    GLuint colorTex = 0;
    GLuint rbo = 0;
    GLuint quadVao = 0;
    GLuint quadVbo = 0;
    int width = 0;
    int height = 0;
    int mode = 0; // 0 = Normal, 1 = Vignette, 2 = Grayscale, 3 = Edge Detection

    Shader shader;

    bool init(int w, int h);
    void resize(int w, int h);
    void beginScene();
    void endAndDraw();
    void cycleMode();
    std::string modeName() const;
    void destroy();

private:
    void createFramebuffer(int w, int h);
    void destroyFramebuffer();
};
