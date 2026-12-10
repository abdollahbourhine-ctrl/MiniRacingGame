#pragma once
#include <glm/glm.hpp>
#include <vector>

struct TrackFrame {
    glm::vec3 pos;
    glm::vec3 tangent;
    glm::vec3 left;
    float yaw;
};

struct TrackNear {
    int idx;
    float t;
    glm::vec2 closest;
    float dist;
};

struct Obstacle {
    float x;
    float z;
    float radius;
};

class Track {
public:
    static constexpr float A = 32.0f;
    static constexpr float B = 20.0f;
    static constexpr float ROAD_W = 8.0f;
    static constexpr int NSEG = 72;
    static constexpr float WALL_LIMIT = 5.15f;

    std::vector<glm::vec2> segA;
    std::vector<glm::vec2> segB;
    std::vector<Obstacle> obstacles;

    void initSegments();
    static TrackFrame frameAt(float theta);
    TrackNear nearestPoint(glm::vec2 pt) const;
};
