#pragma once
#include "SceneNode.h"
#include "Track.h"
#include <glm/glm.hpp>

enum class RaceState { Countdown, Racing, Finished };

class Car {
public:
    static constexpr int TOTAL_LAPS = 5;
    static constexpr float VMAX = 22.0f;
    static constexpr float CAR_R = 0.85f;
    static constexpr float WHEEL_BASE = 2.2f;

    glm::vec2 pos = glm::vec2(0.0f);
    float yaw = 0.0f;
    float speed = 0.0f;
    float steer = 0.0f;
    float wheelSpin = 0.0f;

    RaceState state = RaceState::Countdown;
    float countdownTimer = 3.0f;
    float goBannerTimer = 0.0f;
    float raceTime = 0.0f;
    float lapStart = 0.0f;
    float bestLap = -1.0f;
    float totalTime = 0.0f;
    float prevProgress = 0.0f;
    int lapsDone = 0;
    bool passedHalf = false;
    bool startCrossed = false;

    bool headlightsOn = true;

    // Scene graph handles for 3-level hierarchy:
    // CarRoot (L1) -> WheelSteer[i] (L2) -> WheelSpin[i] (L3)
    SceneNode* rootNode = nullptr;
    SceneNode* wheelSteerNodes[4] = {nullptr, nullptr, nullptr, nullptr};
    SceneNode* wheelSpinNodes[4] = {nullptr, nullptr, nullptr, nullptr};
    SceneNode* headlightNodes[2] = {nullptr, nullptr};

    void buildHierarchy(SceneNode* parent, const Mesh& cube, const Mesh& cyl,
                        GLuint bodyDiff, GLuint bodySpec, int selectId);
    void reset(const Track& track);
    void update(float dt, bool accel, bool brake, float steerInput, const Track& track);
    void syncSceneGraph();

    glm::vec3 forward3D() const;
    glm::vec3 left3D() const;
};
