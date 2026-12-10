#pragma once
#include <glad/glad.h>
#include <string>
#include <vector>

namespace TextureLoader {
    // Loads a 2D texture with stb_image and generates mipmaps (glGenerateMipmap)
    GLuint load2D(const std::string& path, bool repeat = true);

    // Loads a 6-face cubemap texture for the skybox
    GLuint loadCubemap(const std::vector<std::string>& faces);
}
