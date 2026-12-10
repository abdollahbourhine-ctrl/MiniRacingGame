#include "Track.h"
#include <cmath>

static constexpr float PI_TRK = 3.14159265358979f;

TrackFrame Track::frameAt(float theta) {
    glm::vec3 p(A * std::cos(theta), 0.0f, B * std::sin(theta));
    glm::vec3 t = glm::normalize(glm::vec3(-A * std::sin(theta), 0.0f, B * std::cos(theta)));
    glm::vec3 l(-t.z, 0.0f, t.x);
    float yaw = std::atan2(-t.z, t.x);
    return {p, t, l, yaw};
}

void Track::initSegments() {
    segA.resize(NSEG);
    segB.resize(NSEG);
    for (int i = 0; i < NSEG; ++i) {
        glm::vec3 p0 = frameAt(2.0f * PI_TRK * i / NSEG).pos;
        glm::vec3 p1 = frameAt(2.0f * PI_TRK * (i + 1) / NSEG).pos;
        segA[i] = glm::vec2(p0.x, p0.z);
        segB[i] = glm::vec2(p1.x, p1.z);
    }
}

TrackNear Track::nearestPoint(glm::vec2 pt) const {
    TrackNear best{0, 0.0f, glm::vec2(0.0f), 1e9f};
    for (int i = 0; i < static_cast<int>(segA.size()); ++i) {
        glm::vec2 a = segA[i];
        glm::vec2 ab = segB[i] - a;
        float abLen2 = glm::dot(ab, ab);
        float t = (abLen2 > 1e-6f) ? glm::clamp(glm::dot(pt - a, ab) / abLen2, 0.0f, 1.0f) : 0.0f;
        glm::vec2 q = a + ab * t;
        float d = glm::length(pt - q);
        if (d < best.dist) {
            best = {i, t, q, d};
        }
    }
    return best;
}
