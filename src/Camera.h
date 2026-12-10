#pragma once
#include <glm/glm.hpp>
#include <string>

enum class CamMode { Follow, Free, Orbital, Top };

class Camera {
public:
    CamMode mode = CamMode::Follow;

    // Free camera state
    glm::vec3 freePos = glm::vec3(0.0f, 16.0f, 58.0f);
    float freeYaw = -90.0f;
    float freePitch = -22.0f;
    float moveSpeed = 16.0f;

    // Orbital camera state (orbits around car or scene center)
    float orbitYaw = 35.0f;
    float orbitPitch = 25.0f;
    float orbitDistance = 16.0f;
    bool orbitAroundCar = true;

    // Follow camera state
    glm::vec3 followPos = glm::vec3(0.0f, 5.0f, 10.0f);
    float followHeading = 0.0f;
    bool snapFollow = true;

    void cycleMode();
    std::string modeName() const;

    void onMouseMove(float dx, float dy);
    void onScroll(float dy);
    void updateFree(float dt, bool forward, bool backward, bool left, bool right, bool up, bool down, bool boost);
    void updateOrbital(float dt, bool left, bool right, bool up, bool down);
    void updateFollow(float dt, const glm::vec2& carPos, float carYaw);

    glm::vec3 getPosition(const glm::vec2& carPos) const;
    glm::mat4 getViewMatrix(const glm::vec2& carPos, float carYaw) const;
};
