// colors.h - every colour used by the game, in one place (flat RGB, values 0..1).
//
// Colour pass (J4). This file was written with the help of Claude (Anthropic); it is
// declared in README.md and in the report. To restyle the game, only edit this file.
#pragma once
#include <glm/glm.hpp>

namespace Colors {
using glm::vec3;

// ---- environment
inline const vec3 SKY      (0.53f, 0.74f, 0.92f);   // glClearColor
inline const vec3 GRASS    (0.18f, 0.42f, 0.18f);   // ground
inline const vec3 GRID     (0.13f, 0.30f, 0.13f);   // thin grid lines on the ground

// ---- track
inline const vec3 ASPHALT_A(0.25f, 0.25f, 0.28f);   // road segments alternate A / B
inline const vec3 ASPHALT_B(0.20f, 0.20f, 0.23f);
inline const vec3 KERB_RED (0.85f, 0.12f, 0.12f);   // kerbs alternate red / white
inline const vec3 KERB_WHITE(0.95f, 0.95f, 0.95f);
inline const vec3 WALL_LIGHT(0.72f, 0.72f, 0.75f);  // barriers alternate light / dark
inline const vec3 WALL_DARK (0.52f, 0.54f, 0.60f);
inline const vec3 START_LINE(0.95f, 0.95f, 0.95f);

// ---- props
inline const vec3 POLE     (0.30f, 0.30f, 0.34f);   // lamp posts, gate posts, sign posts
inline const vec3 LAMP     (1.00f, 0.88f, 0.45f);   // lamp bulbs
inline const vec3 GATE     (0.85f, 0.10f, 0.10f);   // start gate beam
inline const vec3 CONE     (1.00f, 0.45f, 0.05f);
inline const vec3 CRATE    (0.60f, 0.40f, 0.20f);
inline const vec3 SIGN     (0.12f, 0.40f, 0.85f);

// ---- car
inline const vec3 CAR_BODY (0.80f, 0.08f, 0.08f);
inline const vec3 CAR_CABIN(0.15f, 0.22f, 0.32f);
inline const vec3 TYRE     (0.08f, 0.08f, 0.08f);

// ---- outlines: dark lines on bright objects, light lines on very dark ones (tyres)
inline vec3 outline(const vec3& c) {
    float lum = 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;
    float g = lum < 0.2f ? 0.45f : 0.04f;
    return vec3(g);
}
}  // namespace Colors
