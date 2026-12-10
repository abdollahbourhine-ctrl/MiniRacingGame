#include "SceneNode.h"

SceneNode* SceneNode::addChild(std::unique_ptr<SceneNode> child) {
    SceneNode* ptr = child.get();
    children.push_back(std::move(child));
    return ptr;
}

void SceneNode::updateHierarchy(const glm::mat4& parentWorld) {
    worldTransform = parentWorld * localTransform;
    for (auto& child : children) {
        child->updateHierarchy(worldTransform);
    }
}
