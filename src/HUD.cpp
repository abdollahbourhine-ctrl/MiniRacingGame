#include "HUD.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

struct Glyph { char c; const char* r[7]; };
static const Glyph FONT[] = {
    {'0', {".XXX.", "X...X", "X..XX", "X.X.X", "XX..X", "X...X", ".XXX."}},
    {'1', {"..X..", ".XX..", "..X..", "..X..", "..X..", "..X..", ".XXX."}},
    {'2', {".XXX.", "X...X", "....X", "...X.", "..X..", ".X...", "XXXXX"}},
    {'3', {"XXXXX", "...X.", "..X..", "...X.", "....X", "X...X", ".XXX."}},
    {'4', {"...X.", "..XX.", ".X.X.", "X..X.", "XXXXX", "...X.", "...X."}},
    {'5', {"XXXXX", "X....", "XXXX.", "....X", "....X", "X...X", ".XXX."}},
    {'6', {"..XX.", ".X...", "X....", "XXXX.", "X...X", "X...X", ".XXX."}},
    {'7', {"XXXXX", "....X", "...X.", "..X..", ".X...", ".X...", ".X..."}},
    {'8', {".XXX.", "X...X", "X...X", ".XXX.", "X...X", "X...X", ".XXX."}},
    {'9', {".XXX.", "X...X", "X...X", ".XXXX", "....X", "...X.", ".XX.."}},
    {'A', {".XXX.", "X...X", "X...X", "XXXXX", "X...X", "X...X", "X...X"}},
    {'B', {"XXXX.", "X...X", "X...X", "XXXX.", "X...X", "X...X", "XXXX."}},
    {'C', {".XXX.", "X...X", "X....", "X....", "X....", "X...X", ".XXX."}},
    {'D', {"XXXX.", "X...X", "X...X", "X...X", "X...X", "X...X", "XXXX."}},
    {'E', {"XXXXX", "X....", "X....", "XXXX.", "X....", "X....", "XXXXX"}},
    {'F', {"XXXXX", "X....", "X....", "XXXX.", "X....", "X....", "X...."}},
    {'G', {".XXX.", "X...X", "X....", "X.XXX", "X...X", "X...X", ".XXXX"}},
    {'H', {"X...X", "X...X", "X...X", "XXXXX", "X...X", "X...X", "X...X"}},
    {'I', {".XXX.", "..X..", "..X..", "..X..", "..X..", "..X..", ".XXX."}},
    {'J', {"..XXX", "...X.", "...X.", "...X.", "X..X.", "X..X.", ".XX.."}},
    {'K', {"X...X", "X..X.", "X.X..", "XX...", "X.X..", "X..X.", "X...X"}},
    {'L', {"X....", "X....", "X....", "X....", "X....", "X....", "XXXXX"}},
    {'M', {"X...X", "XX.XX", "X.X.X", "X.X.X", "X...X", "X...X", "X...X"}},
    {'N', {"X...X", "XX..X", "X.X.X", "X..XX", "X...X", "X...X", "X...X"}},
    {'O', {".XXX.", "X...X", "X...X", "X...X", "X...X", "X...X", ".XXX."}},
    {'P', {"XXXX.", "X...X", "X...X", "XXXX.", "X....", "X....", "X...."}},
    {'Q', {".XXX.", "X...X", "X...X", "X...X", "X.X.X", "X..X.", ".XX.X"}},
    {'R', {"XXXX.", "X...X", "X...X", "XXXX.", "X.X..", "X..X.", "X...X"}},
    {'S', {".XXXX", "X....", "X....", ".XXX.", "....X", "....X", "XXXX."}},
    {'T', {"XXXXX", "..X..", "..X..", "..X..", "..X..", "..X..", "..X.."}},
    {'U', {"X...X", "X...X", "X...X", "X...X", "X...X", "X...X", ".XXX."}},
    {'V', {"X...X", "X...X", "X...X", "X...X", "X...X", ".X.X.", "..X.."}},
    {'W', {"X...X", "X...X", "X...X", "X.X.X", "X.X.X", "XX.XX", "X...X"}},
    {'X', {"X...X", "X...X", ".X.X.", "..X..", ".X.X.", "X...X", "X...X"}},
    {'Y', {"X...X", "X...X", ".X.X.", "..X..", "..X..", "..X..", "..X.."}},
    {'Z', {"XXXXX", "....X", "...X.", "..X..", ".X...", "X....", "XXXXX"}},
    {':', {".....", "..X..", "..X..", ".....", "..X..", "..X..", "....."}},
    {'.', {".....", ".....", ".....", ".....", ".....", ".XX..", ".XX.."}},
    {'/', {"....X", "....X", "...X.", "..X..", ".X...", "X....", "X...."}},
    {'!', {"..X..", "..X..", "..X..", "..X..", "..X..", ".....", "..X.."}},
    {'-', {".....", ".....", ".....", "XXXXX", ".....", ".....", "....."}},
    {'+', {".....", "..X..", "..X..", "XXXXX", "..X..", "..X..", "....."}},
    {'_', {".....", ".....", ".....", ".....", ".....", ".....", "XXXXX"}},
};

static const Glyph* findGlyph(char c) {
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    for (const auto& g : FONT) {
        if (g.c == c) return &g;
    }
    return nullptr;
}

bool HUD::init() {
    if (!shader.loadFromFiles("shaders/hud.vert", "shaders/hud.frag")) {
        return false;
    }
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (const void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (const void*)(2 * sizeof(float)));
    glBindVertexArray(0);
    return true;
}

void HUD::clear() { vertices.clear(); }

void HUD::addRect(float x, float y, float w, float h, float r, float g, float b, float a) {
    const float q[6][2] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y}, {x + w, y + h}, {x, y + h}};
    for (const auto& p : q) {
        vertices.insert(vertices.end(), {p[0], p[1], r, g, b, a});
    }
}

void HUD::addText(const std::string& s, float x, float y, float px, float r, float g, float b, float a) {
    for (char c : s) {
        if (const Glyph* gl = findGlyph(c)) {
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (gl->r[row][col] == 'X') {
                        addRect(x + col * px, y + row * px, px, px, r, g, b, a);
                    }
                }
            }
        }
        x += 6.0f * px;
    }
}

float HUD::textWidth(const std::string& s, float px) const {
    return s.empty() ? 0.0f : (static_cast<float>(s.size()) * 6.0f - 1.0f) * px;
}

void HUD::renderFrame(int winW, int winH, const Car& car, const std::string& camName,
                      const std::string& todName, const std::string& postName,
                      const std::string& selectedName, bool fogOn, bool shadowsOn,
                      bool lightsOn, bool gateOpen, float fps, bool paused) {
    clear();
    const float u = static_cast<float>(winH) / 720.0f;
    auto fmt = [](float t) {
        int cs = static_cast<int>(t * 100.0f);
        char b[24];
        std::snprintf(b, sizeof b, "%02d:%02d.%02d", cs / 6000, (cs / 100) % 60, cs % 100);
        return std::string(b);
    };
    const float OR[3] = {1.0f, 0.55f, 0.1f};
    const float TQ[3] = {0.2f, 0.85f, 0.8f};
    const float WH[3] = {1.0f, 1.0f, 1.0f};

    // Left telemetry box
    addRect(20 * u, 20 * u, 330 * u, 118 * u, 0.04f, 0.04f, 0.07f, 0.65f);
    addRect(20 * u, 20 * u, 6 * u, 118 * u, OR[0], OR[1], OR[2]);
    addText("TIME " + fmt(car.raceTime), 42 * u, 34 * u, 3 * u, 1, 1, 1);
    addText("LAP " + std::to_string(std::min(car.lapsDone + 1, Car::TOTAL_LAPS)) + "/" + std::to_string(Car::TOTAL_LAPS),
            42 * u, 64 * u, 3 * u, OR[0], OR[1], OR[2]);
    addText("BEST " + (car.bestLap < 0.0f ? std::string("--:--.--") : fmt(car.bestLap)),
            42 * u, 94 * u, 3 * u, TQ[0], TQ[1], TQ[2]);

    // Right top status box (FPS, Camera, Scene settings)
    addRect(winW - 320 * u, 16 * u, 300 * u, 126 * u, 0.04f, 0.04f, 0.07f, 0.65f);
    std::string fpsStr = std::to_string(static_cast<int>(std::round(fps))) + " FPS  " + camName;
    addText(fpsStr, winW - 306 * u, 26 * u, 2 * u, 1, 1, 1);
    addText("T TIME:" + todName + "  L LIGHTS:" + (lightsOn ? "ON" : "OFF"),
            winW - 306 * u, 50 * u, 1.8f * u, TQ[0], TQ[1], TQ[2]);
    addText("F FOG:" + std::string(fogOn ? "ON" : "OFF") + "  O SHADOW:" + (shadowsOn ? "ON" : "OFF"),
            winW - 306 * u, 72 * u, 1.8f * u, OR[0], OR[1], OR[2]);
    addText("P FX:" + postName + "  E GATE:" + (gateOpen ? "OPEN" : "SHUT"),
            winW - 306 * u, 94 * u, 1.8f * u, 0.85f, 0.85f, 0.9f);
    addText("SEL:" + selectedName, winW - 306 * u, 116 * u, 1.8f * u, 1.0f, 0.9f, 0.3f);

    // Bottom right speedometer
    addRect(winW - 300 * u, winH - 150 * u, 280 * u, 130 * u, 0.04f, 0.04f, 0.07f, 0.65f);
    std::string spd = std::to_string(static_cast<int>(std::fabs(car.speed) * 3.6f));
    addText(spd, winW - 280 * u, winH - 135 * u, 9 * u, 1, 1, 1);
    addText("KM/H", winW - 280 * u + textWidth(spd, 9 * u) + 16 * u, winH - 135 * u + 42 * u, 3 * u, OR[0], OR[1], OR[2]);
    addRect(winW - 280 * u, winH - 50 * u, 240 * u, 14 * u, 0.2f, 0.2f, 0.25f);
    addRect(winW - 280 * u, winH - 50 * u, 240 * u * std::clamp(std::fabs(car.speed) / Car::VMAX, 0.0f, 1.0f), 14 * u, TQ[0], TQ[1], TQ[2]);

    // Bottom hint
    addText("H HELP   C CAM   T DAY/NIGHT   L LIGHTS   E GATE   TAB SELECT   P POSTFX",
            20 * u, winH - 28 * u, 1.8f * u, 1, 1, 1, 0.8f);

    auto center = [&](const std::string& s, float y, float px, const float* c) {
        addText(s, (winW - textWidth(s, px)) * 0.5f, y, px, c[0], c[1], c[2]);
    };

    if (car.state == RaceState::Countdown) {
        center(std::to_string(static_cast<int>(std::ceil(car.countdownTimer))), winH * 0.30f, 20 * u, OR);
    } else if (car.goBannerTimer > 0.0f) {
        center("GO!", winH * 0.30f, 16 * u, TQ);
    }
    if (car.state == RaceState::Finished) {
        addRect(0, 0, static_cast<float>(winW), static_cast<float>(winH), 0, 0, 0, 0.55f);
        center("FINISH", winH * 0.22f, 12 * u, OR);
        center("TOTAL TIME " + fmt(car.totalTime), winH * 0.50f, 5 * u, WH);
        center("BEST LAP " + fmt(car.bestLap), winH * 0.60f, 4 * u, TQ);
        center("PRESS R TO RESTART", winH * 0.76f, 3 * u, WH);
    }
    if (paused) {
        addRect(0, 0, static_cast<float>(winW), static_cast<float>(winH), 0, 0, 0, 0.6f);
        center("PAUSED", winH * 0.30f, 10 * u, OR);
        center("ESC RESUME", winH * 0.55f, 3 * u, WH);
        center("R RESTART", winH * 0.62f, 3 * u, WH);
        center("X EXIT", winH * 0.69f, 3 * u, WH);
    }

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader.use();
    shader.setVec2("uScreen", glm::vec2(static_cast<float>(winW), static_cast<float>(winH)));
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size() / 6));
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glBindVertexArray(0);
}

void HUD::destroy() {
    if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
    if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
    shader.destroy();
}
