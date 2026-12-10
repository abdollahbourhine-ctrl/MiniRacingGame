#pragma once
#include "Shader.h"
#include "Mesh.h"
#include "Model.h"
#include "SceneNode.h"
#include "Track.h"
#include "Car.h"
#include "Camera.h"
#include "Skybox.h"
#include "ShadowMap.h"
#include "PostProcessor.h"
#include "InstancedGrass.h"
#include "HUD.h"
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

enum class TimeOfDay { Day, Sunset, Night };

struct SelectableTarget {
    int id;
    std::string name;
    glm::vec3 center;
    float radius;
};

class Scene {
public:
    Track track;
    Car car;
    Camera camera;

    Skybox skybox;
    ShadowMap shadowMap;
    PostProcessor postProcessor;
    InstancedGrass instancedGrass;
    HUD hud;

    Shader phongShader;
    Shader outlineShader;

    // Shared primitive meshes
    Mesh cubeMesh;
    Mesh cylMesh;
    Mesh coneMesh;
    Mesh sphereMesh;

    // Assimp imported models (E3)
    Model grandstandModel;
    Model marshalTowerModel;
    Model pineTreeModel;

    // Textures (E4)
    GLuint texAsphaltDiff = 0, texAsphaltSpec = 0;
    GLuint texGrassDiff = 0;
    GLuint texCrateDiff = 0, texCrateSpec = 0;
    GLuint texBarrierDiff = 0;
    GLuint texKerbDiff = 0;
    GLuint texCheckerDiff = 0;
    GLuint texSignDiff = 0;
    GLuint texCarDiff = 0, texCarSpec = 0;

    // Scene Graph Root (E6)
    std::unique_ptr<SceneNode> root;

    // Animated scene graph nodes
    SceneNode* gateArmPivot = nullptr;     // Interactive start barrier (E7)
    SceneNode* radarTurretNode = nullptr;  // L2 child on marshal tower (E6)
    SceneNode* radarDishNode = nullptr;    // L3 grandchild on marshal tower (E6)
    SceneNode* beaconBulbNode = nullptr;   // Pulsing caution beacon (E5)
    std::vector<SceneNode*> lampBulbNodes;
    std::vector<glm::vec3> lampLightPositions;

    // Interactive & visual state
    TimeOfDay timeOfDay = TimeOfDay::Day;
    bool lightsEnabled = true;
    bool gateOpen = false;
    float gateAngle = 0.0f;

    bool fogEnabled = true;
    float fogDensity = 0.0085f;
    bool shadowsEnabled = true;

    int selectedId = 1; // Default highlight on Car or cycle with Tab / click
    float elapsedTime = 0.0f;

    bool init(int winW, int winH);
    void update(float dt, float rawDt, bool accel, bool brake, float steerIn,
                bool camFwd, bool camBack, bool camLeft, bool camRight,
                bool camUp, bool camDown, bool camBoost);
    void render(int winW, int winH, float fps, bool paused);

    void cycleTimeOfDay();
    void toggleLights();
    void toggleGate();
    void toggleFog();
    void adjustFogDensity(float delta);
    void toggleShadows();
    void cyclePostProcess();
    void cycleSelection();
    void tryPickAtScreenPos(double mouseX, double mouseY, int winW, int winH);
    std::string timeOfDayName() const;
    std::string selectedName() const;
    static void printControlsToConsole();

    void destroy();

private:
    struct DrawItem {
        const SceneNode* node;
        const Mesh* mesh;
        Material mat;
        glm::mat4 model;
        float distToCam;
    };

    void buildSceneGraph();
    void collectDrawItems(const SceneNode* node, const glm::vec3& camPos,
                          std::vector<DrawItem>& opaque, std::vector<DrawItem>& transparent) const;
    void setupLightingUniforms(const glm::vec3& camPos, const glm::vec3& sunDir,
                               const glm::vec3& sunDiff, const glm::vec3& sunAmb,
                               const glm::vec3& sunSpec, const glm::vec3& fogCol) const;
    void drawItemWithPhong(const DrawItem& item) const;
    void getEnvironmentParams(glm::vec3& sunDir, glm::vec3& sunAmb, glm::vec3& sunDiff,
                              glm::vec3& sunSpec, glm::vec3& skyTint, glm::vec3& fogCol) const;
    std::vector<SelectableTarget> getSelectableTargets() const;
};
