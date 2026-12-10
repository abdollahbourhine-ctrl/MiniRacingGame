#include "Car.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

static constexpr float PI_CAR = 3.14159265358979f;
static float wrapPi(float a) {
    while (a > PI_CAR) a -= 2.0f * PI_CAR;
    while (a < -PI_CAR) a += 2.0f * PI_CAR;
    return a;
}

void Car::buildHierarchy(SceneNode* parent, const Mesh& cube, const Mesh& cyl,
                         GLuint bodyDiff, GLuint bodySpec, int selectId) {
    auto root = std::make_unique<SceneNode>("CarChassisRoot");
    root->selectable = true;
    root->selectId = selectId;
    rootNode = parent->addChild(std::move(root));

    // Main chassis body (textured diffuse + specular!)
    auto body = std::make_unique<SceneNode>("CarBody");
    body->mesh = &cube;
    body->useMaterialOverride = true;
    body->materialOverride.diffuseMap = bodyDiff;
    body->materialOverride.specularMap = bodySpec;
    body->materialOverride.shininess = 96.0f;
    body->localTransform = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.58f, 0.0f)),
                                      glm::vec3(3.4f, 0.56f, 1.7f));
    body->selectable = true;
    body->selectId = selectId;
    rootNode->addChild(std::move(body));

    // Cabin (semi-transparent tinted glass roof/cabin!)
    auto cabin = std::make_unique<SceneNode>("CarCabinGlass");
    cabin->mesh = &cube;
    cabin->useMaterialOverride = true;
    cabin->materialOverride.colorTint = glm::vec3(0.12f, 0.24f, 0.38f);
    cabin->materialOverride.shininess = 128.0f;
    cabin->materialOverride.alpha = 0.72f;
    cabin->transparent = true;
    cabin->localTransform = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(-0.2f, 1.10f, 0.0f)),
                                       glm::vec3(1.65f, 0.48f, 1.32f));
    rootNode->addChild(std::move(cabin));

    // Rear spoiler wing
    auto wing = std::make_unique<SceneNode>("CarSpoiler");
    wing->mesh = &cube;
    wing->useMaterialOverride = true;
    wing->materialOverride.colorTint = glm::vec3(0.12f, 0.12f, 0.15f);
    wing->materialOverride.shininess = 64.0f;
    wing->localTransform = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(-1.55f, 1.08f, 0.0f)),
                                      glm::vec3(0.35f, 0.10f, 1.75f));
    rootNode->addChild(std::move(wing));

    // Headlight lenses (emissive when headlightsOn)
    for (int side = 0; side < 2; ++side) {
        float zOff = (side == 0) ? -0.58f : 0.58f;
        auto hl = std::make_unique<SceneNode>(side == 0 ? "HeadlightL" : "HeadlightR");
        hl->mesh = &cube;
        hl->useMaterialOverride = true;
        hl->materialOverride.colorTint = glm::vec3(1.0f, 0.96f, 0.80f);
        hl->materialOverride.emissive = glm::vec3(0.95f, 0.90f, 0.65f);
        hl->castsShadow = false;
        hl->localTransform = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(1.71f, 0.60f, zOff)),
                                        glm::vec3(0.06f, 0.18f, 0.28f));
        headlightNodes[side] = rootNode->addChild(std::move(hl));
    }

    // 4 Wheels: Level 2 (Steer Knuckle) -> Level 3 (Spinning Wheel + Spoke)
    int idx = 0;
    for (int fx = -1; fx <= 1; fx += 2) {
        for (int fz = -1; fz <= 1; fz += 2) {
            auto steerNode = std::make_unique<SceneNode>(fx > 0 ? "FrontWheelSteer" : "RearWheelMount");
            steerNode->localTransform = glm::translate(glm::mat4(1.0f), glm::vec3(fx * 1.1f, 0.40f, fz * 0.96f));
            SceneNode* steerPtr = rootNode->addChild(std::move(steerNode));
            wheelSteerNodes[idx] = steerPtr;

            auto spinNode = std::make_unique<SceneNode>("WheelSpinAxle");
            SceneNode* spinPtr = steerPtr->addChild(std::move(spinNode));
            wheelSpinNodes[idx] = spinPtr;

            // Tire cylinder
            auto tire = std::make_unique<SceneNode>("Tire");
            tire->mesh = &cyl;
            tire->useMaterialOverride = true;
            tire->materialOverride.colorTint = glm::vec3(0.10f, 0.10f, 0.11f);
            tire->materialOverride.shininess = 16.0f;
            glm::mat4 tM = glm::rotate(glm::mat4(1.0f), PI_CAR * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
            tM = glm::scale(tM, glm::vec3(0.80f, 0.38f, 0.80f));
            tire->localTransform = tM;
            spinPtr->addChild(std::move(tire));

            // Silver spoke bar on outer face so wheel spin is visibly obvious
            auto spoke = std::make_unique<SceneNode>("WheelSpoke");
            spoke->mesh = &cube;
            spoke->useMaterialOverride = true;
            spoke->materialOverride.colorTint = glm::vec3(0.82f, 0.84f, 0.88f);
            spoke->materialOverride.shininess = 96.0f;
            spoke->localTransform = glm::scale(
                glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, fz * 0.19f)),
                glm::vec3(0.56f, 0.12f, 0.05f)
            );
            spinPtr->addChild(std::move(spoke));

            ++idx;
        }
    }
}

void Car::reset(const Track& track) {
    TrackFrame f = Track::frameAt(-0.12f);
    pos = glm::vec2(f.pos.x, f.pos.z);
    yaw = f.yaw;
    speed = 0.0f;
    steer = 0.0f;
    wheelSpin = 0.0f;
    state = RaceState::Countdown;
    countdownTimer = 3.0f;
    goBannerTimer = 0.0f;
    raceTime = 0.0f;
    lapStart = 0.0f;
    bestLap = -1.0f;
    totalTime = 0.0f;
    lapsDone = 0;
    passedHalf = false;
    startCrossed = false;
    TrackNear n = track.nearestPoint(pos);
    prevProgress = n.idx + n.t;
    syncSceneGraph();
}

void Car::update(float dt, bool accel, bool brake, float steerInput, const Track& track) {
    if (state == RaceState::Countdown) {
        countdownTimer -= dt;
        if (countdownTimer <= 0.0f) {
            state = RaceState::Racing;
            goBannerTimer = 0.9f;
            raceTime = 0.0f;
        }
    } else if (state == RaceState::Racing) {
        raceTime += dt;
    }
    if (goBannerTimer > 0.0f) goBannerTimer -= dt;

    float sdt = std::min(dt, 0.05f);
    if (sdt > 0.0f) {
        float acc = 0.0f;
        if (accel) acc = (speed >= 0.0f) ? 14.0f * (1.0f - speed / VMAX) : 25.0f;
        else if (brake) acc = (speed > 0.0f) ? -26.0f : (speed > -6.0f ? -8.0f : 0.0f);
        else if (speed != 0.0f) {
            float dec = (4.0f + 0.15f * std::fabs(speed)) * sdt;
            speed = (std::fabs(speed) <= dec) ? 0.0f : speed - (speed > 0.0f ? dec : -dec);
        }
        speed = std::clamp(speed + acc * sdt, -6.0f, VMAX);

        float steerMax = 0.55f / (1.0f + 0.09f * std::fabs(speed));
        float target = steerInput * steerMax;
        float rate = 3.5f * sdt;
        steer += std::clamp(target - steer, -rate, rate);
        yaw = wrapPi(yaw + speed / WHEEL_BASE * std::tan(steer) * sdt);

        glm::vec2 fwd(std::cos(yaw), -std::sin(yaw));
        pos += fwd * speed * sdt;
        wheelSpin += speed * sdt / 0.4f;

        bool hitWall = false, hitObj = false;
        for (int it = 0; it < 2; ++it) {
            glm::vec2 f2(std::cos(yaw), -std::sin(yaw));
            glm::vec2 pts[2] = {pos + f2 * 1.0f, pos - f2 * 1.0f};
            for (const auto& pt : pts) {
                TrackNear n = track.nearestPoint(pt);
                if (n.dist > Track::WALL_LIMIT) {
                    glm::vec2 outDir = (pt - n.closest) / n.dist;
                    pos -= outDir * (n.dist - Track::WALL_LIMIT);
                    hitWall = true;
                }
                for (const auto& o : track.obstacles) {
                    glm::vec2 d = pt - glm::vec2(o.x, o.z);
                    float dist = glm::length(d);
                    float minD = CAR_R + o.radius;
                    if (dist < minD && dist > 1e-4f) {
                        pos += d / dist * (minD - dist);
                        hitObj = true;
                    }
                }
            }
        }
        if (hitWall) speed *= std::exp(-3.0f * sdt);
        if (hitObj)  speed *= (std::fabs(speed) > 2.0f) ? 0.6f : 0.95f;

        TrackNear n = track.nearestPoint(pos);
        float prog = n.idx + n.t;
        if (state == RaceState::Racing) {
            if (prevProgress < Track::NSEG * 0.5f && prog >= Track::NSEG * 0.5f && prog - prevProgress < Track::NSEG * 0.25f) {
                passedHalf = true;
            }
            if (prevProgress > Track::NSEG * 0.75f && prog < Track::NSEG * 0.25f) {
                if (!startCrossed) {
                    startCrossed = true;
                    lapStart = raceTime;
                } else if (passedHalf) {
                    float lt = raceTime - lapStart;
                    bestLap = (bestLap < 0.0f) ? lt : std::min(bestLap, lt);
                    lapStart = raceTime;
                    passedHalf = false;
                    ++lapsDone;
                    if (lapsDone >= TOTAL_LAPS) {
                        state = RaceState::Finished;
                        totalTime = raceTime;
                    }
                }
            }
        }
        prevProgress = prog;
    }

    syncSceneGraph();
}

void Car::syncSceneGraph() {
    if (!rootNode) return;
    rootNode->localTransform = glm::rotate(
        glm::translate(glm::mat4(1.0f), glm::vec3(pos.x, 0.1f, pos.y)),
        yaw, glm::vec3(0.0f, 1.0f, 0.0f)
    );

    int idx = 0;
    for (int fx = -1; fx <= 1; fx += 2) {
        for (int fz = -1; fz <= 1; fz += 2) {
            if (wheelSteerNodes[idx]) {
                glm::mat4 sm = glm::translate(glm::mat4(1.0f), glm::vec3(fx * 1.1f, 0.40f, fz * 0.96f));
                if (fx > 0) sm = glm::rotate(sm, steer, glm::vec3(0.0f, 1.0f, 0.0f));
                wheelSteerNodes[idx]->localTransform = sm;
            }
            if (wheelSpinNodes[idx]) {
                wheelSpinNodes[idx]->localTransform = glm::rotate(glm::mat4(1.0f), -wheelSpin, glm::vec3(0.0f, 0.0f, 1.0f));
            }
            ++idx;
        }
    }

    for (int i = 0; i < 2; ++i) {
        if (headlightNodes[i]) {
            headlightNodes[i]->materialOverride.emissive = headlightsOn
                ? glm::vec3(1.1f, 1.0f, 0.75f)
                : glm::vec3(0.0f);
        }
    }
}

glm::vec3 Car::forward3D() const {
    return glm::vec3(std::cos(yaw), 0.0f, -std::sin(yaw));
}

glm::vec3 Car::left3D() const {
    return glm::vec3(std::sin(yaw), 0.0f, std::cos(yaw));
}
