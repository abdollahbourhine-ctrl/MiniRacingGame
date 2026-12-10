#pragma once
#include "Mesh.h"
#include "Model.h"
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

class SceneNode {
public:
    std::string name;
    glm::mat4 localTransform = glm::mat4(1.0f);
    glm::mat4 worldTransform = glm::mat4(1.0f);

    // Optional single mesh + override material
    const Mesh* mesh = nullptr;
    Material materialOverride;
    bool useMaterialOverride = false;

    // Optional Assimp model
    const Model* model = nullptr;

    bool castsShadow = true;
    bool transparent = false;
    bool selectable = false;
    int selectId = -1;

    std::vector<std::unique_ptr<SceneNode>> children;

    SceneNode(const std::string& nodeName = "Node") : name(nodeName) {}

    SceneNode* addChild(std::unique_ptr<SceneNode> child);
    void updateHierarchy(const glm::mat4& parentWorld = glm::mat4(1.0f));
};
