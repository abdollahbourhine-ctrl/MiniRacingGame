#include "Model.h"
#include "AssetPath.h"
#include "Texture.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <cstdio>

bool Model::load(const std::string& path) {
    std::string resolved = resolveAssetPath(path);
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        resolved,
        aiProcess_Triangulate | aiProcess_GenSmoothNormals
    );
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        std::fprintf(stderr, "Assimp error loading %s: %s\n", path.c_str(), importer.GetErrorString());
        return false;
    }

    size_t slash = path.find_last_of("/\\");
    directory = (slash != std::string::npos) ? path.substr(0, slash) : ".";

    processNode(scene->mRootNode, scene);
    return !meshes.empty();
}

void Model::processNode(aiNode* node, const aiScene* scene) {
    for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(processMesh(mesh, scene));
    }
    for (unsigned int i = 0; i < node->mNumChildren; ++i) {
        processNode(node->mChildren[i], scene);
    }
}

Mesh Model::processMesh(aiMesh* mesh, const aiScene* scene) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    vertices.reserve(mesh->mNumVertices);
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
        Vertex v{};
        v.pos = {mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z};
        if (mesh->HasNormals()) {
            v.normal = {mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z};
        } else {
            v.normal = {0.0f, 1.0f, 0.0f};
        }
        if (mesh->mTextureCoords[0]) {
            v.texCoord = {mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y};
        } else {
            v.texCoord = {0.0f, 0.0f};
        }
        vertices.push_back(v);
    }

    for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
        const aiFace& face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; ++j) {
            indices.push_back(face.mIndices[j]);
        }
    }

    Mesh out;
    out.upload(vertices, indices);

    if (mesh->mMaterialIndex < scene->mNumMaterials) {
        aiMaterial* mat = scene->mMaterials[mesh->mMaterialIndex];
        aiColor3D kd(1.0f, 1.0f, 1.0f);
        if (mat->Get(AI_MATKEY_COLOR_DIFFUSE, kd) == AI_SUCCESS) {
            out.material.colorTint = {kd.r, kd.g, kd.b};
        }
        float shininess = 32.0f;
        if (mat->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS && shininess > 1.0f) {
            out.material.shininess = shininess;
        }
        out.material.diffuseMap = loadMaterialTexture(mat, aiTextureType_DIFFUSE);
        out.material.specularMap = loadMaterialTexture(mat, aiTextureType_SPECULAR);
    }

    return out;
}

GLuint Model::loadMaterialTexture(aiMaterial* mat, aiTextureType type) {
    if (mat->GetTextureCount(type) == 0) return 0;
    aiString str;
    mat->GetTexture(type, 0, &str);
    std::string rel = str.C_Str();
    // Resolve relative paths like ../textures/foo.png against model directory
    std::string combined = directory + "/" + rel;
    return TextureLoader::load2D(combined, true);
}

void Model::destroy() {
    for (auto& m : meshes) m.destroy();
    meshes.clear();
}
