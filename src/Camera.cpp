#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

static constexpr float PI_CAM = 3.14159265358979f;
static float wrapAnglePi(float a) {
    while (a > PI_CAM) a -= 2.0f * PI_CAM;
    while (a < -PI_CAM) a += 2.0f * PI_CAM;
    return a;
}

void Camera::cycleMode() {
    if (mode == CamMode::Follow) mode = CamMode::Free;
    else if (mode == CamMode::Free) mode = CamMode::Orbital;
    else if (mode == CamMode::Orbital) mode = CamMode::Top;
    else {
        mode = CamMode::Follow;
        snapFollow = true;
    }
}

std::string Camera::modeName() const {
    switch (mode) {
        case CamMode::Follow:  return "FOLLOW CAM";
        case CamMode::Free:    return "FREE CAM";
        case CamMode::Orbital: return "ORBITAL CAM";
        case CamMode::Top:     return "TOP VIEW";
    }
    return "CAM";
}

void Camera::onMouseMove(float dx, float dy) {
    if (mode == CamMode::Free) {
        freeYaw += dx * 0.12f;
        freePitch = std::clamp(freePitch + dy * 0.12f, -89.0f, 89.0f);
    } else if (mode == CamMode::Orbital) {
        orbitYaw += dx * 0.25f;
        orbitPitch = std::clamp(orbitPitch - dy * 0.25f, 5.0f, 82.0f);
    }
}

void Camera::onScroll(float dy) {
    if (mode == CamMode::Free) {
        moveSpeed = std::clamp(moveSpeed + dy * 2.0f, 3.0f, 80.0f);
    } else if (mode == CamMode::Orbital) {
        orbitDistance = std::clamp(orbitDistance - dy * 1.5f, 5.0f, 85.0f);
    }
}

void Camera::updateFree(float dt, bool forward, bool backward, bool left, bool right, bool up, bool down, bool boost) {
    if (mode != CamMode::Free || dt <= 0.0f) return;
    float cy = std::cos(glm::radians(freeYaw));
    float sy = std::sin(glm::radians(freeYaw));
    float cp = std::cos(glm::radians(freePitch));
    float sp = std::sin(glm::radians(freePitch));
    glm::vec3 front = glm::normalize(glm::vec3(cy * cp, sp, sy * cp));
    glm::vec3 rightVec = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
    float v = moveSpeed * dt * (boost ? 3.0f : 1.0f);
    if (forward)  freePos += front * v;
    if (backward) freePos -= front * v;
    if (right)    freePos += rightVec * v;
    if (left)     freePos -= rightVec * v;
    if (up)       freePos.y += v;
    if (down)     freePos.y -= v;
    freePos.y = std::max(freePos.y, 0.6f);
}

void Camera::updateOrbital(float dt, bool left, bool right, bool up, bool down) {
    if (mode != CamMode::Orbital || dt <= 0.0f) return;
    float rotSpeed = 65.0f * dt;
    if (left)  orbitYaw -= rotSpeed;
    if (right) orbitYaw += rotSpeed;
    if (up)    orbitPitch = std::clamp(orbitPitch + rotSpeed * 0.7f, 5.0f, 82.0f);
    if (down)  orbitPitch = std::clamp(orbitPitch - rotSpeed * 0.7f, 5.0f, 82.0f);
}

void Camera::updateFollow(float dt, const glm::vec2& carPos, float carYaw) {
    glm::vec3 carP3(carPos.x, 0.0f, carPos.y);
    if (snapFollow) {
        followHeading = carYaw;
        glm::vec3 camDir(std::cos(followHeading), 0.0f, -std::sin(followHeading));
        followPos = carP3 - camDir * 9.0f + glm::vec3(0.0f, 4.5f, 0.0f);
        snapFollow = false;
        return;
    }
    if (dt <= 0.0f) return;
    followHeading += wrapAnglePi(carYaw - followHeading) * (1.0f - std::exp(-4.0f * dt));
    glm::vec3 camDir(std::cos(followHeading), 0.0f, -std::sin(followHeading));
    glm::vec3 targetPos = carP3 - camDir * 9.0f + glm::vec3(0.0f, 4.5f, 0.0f);
    followPos += (targetPos - followPos) * (1.0f - std::exp(-8.0f * dt));
}

glm::vec3 Camera::getPosition(const glm::vec2& carPos) const {
    if (mode == CamMode::Follow) return followPos;
    if (mode == CamMode::Free)   return freePos;
    if (mode == CamMode::Top)    return glm::vec3(0.0f, 118.0f, 22.0f);

    glm::vec3 target = orbitAroundCar ? glm::vec3(carPos.x, 1.0f, carPos.y) : glm::vec3(0.0f, 1.0f, 0.0f);
    float yr = glm::radians(orbitYaw);
    float pr = glm::radians(orbitPitch);
    return target + glm::vec3(
        orbitDistance * std::cos(pr) * std::cos(yr),
        orbitDistance * std::sin(pr),
        orbitDistance * std::cos(pr) * std::sin(yr)
    );
}

glm::mat4 Camera::getViewMatrix(const glm::vec2& carPos, float carYaw) const {
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    if (mode == CamMode::Follow) {
        glm::vec3 carP3(carPos.x, 0.0f, carPos.y);
        glm::vec2 fw2(std::cos(carYaw), -std::sin(carYaw));
        glm::vec3 lookTarget = carP3 + glm::vec3(fw2.x, 0.0f, fw2.y) * 4.0f + glm::vec3(0.0f, 1.2f, 0.0f);
        return glm::lookAt(followPos, lookTarget, up);
    }
    if (mode == CamMode::Free) {
        float cy = std::cos(glm::radians(freeYaw));
        float sy = std::sin(glm::radians(freeYaw));
        float cp = std::cos(glm::radians(freePitch));
        float sp = std::sin(glm::radians(freePitch));
        glm::vec3 front = glm::normalize(glm::vec3(cy * cp, sp, sy * cp));
        return glm::lookAt(freePos, freePos + front, up);
    }
    if (mode == CamMode::Top) {
        return glm::lookAt(getPosition(carPos), glm::vec3(0.0f, 0.0f, 0.0f), up);
    }
    glm::vec3 target = orbitAroundCar ? glm::vec3(carPos.x, 1.0f, carPos.y) : glm::vec3(0.0f, 1.0f, 0.0f);
    return glm::lookAt(getPosition(carPos), target, up);
}
