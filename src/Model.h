#pragma once
#include "Mesh.h"
#include <assimp/scene.h>
#include <string>
#include <vector>

class Model {
public:
    std::vector<Mesh> meshes;
    std::string directory;

    bool load(const std::string& path);
    void destroy();

private:
    void processNode(aiNode* node, const aiScene* scene);
    Mesh processMesh(aiMesh* mesh, const aiScene* scene);
    GLuint loadMaterialTexture(aiMaterial* mat, aiTextureType type);
};
