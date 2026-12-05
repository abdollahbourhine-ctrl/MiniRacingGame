// Mini Racing Game - J3 : point d'étape (prototype jouable)
// Drivable car (arcade physics), follow camera, collisions (walls + obstacles),
// lap counter, chronometer, start/finish, reset, 2D HUD. Colour pass (branch colors): flat colours, no textures or lighting yet.
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "gl_min.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <cstdio>
#include <vector>
#include <string>
#include <cctype>
#include <algorithm>

using glm::vec3;
using glm::mat4;

// ---------------------------------------------------------------- shaders
static const char* VS = R"(#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 uMVP;
void main(){ gl_Position = uMVP * vec4(aPos, 1.0); }
)";
static const char* FS = R"(#version 330 core
uniform vec3 uColor;
out vec4 FragColor;
void main(){ FragColor = vec4(uColor, 1.0); }
)";

// 2D shaders for the HUD (pixel coordinates, per-vertex RGBA)
static const char* VS2 = R"(#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec4 aCol;
uniform vec2 uScreen;
out vec4 vCol;
void main(){ vCol = aCol; gl_Position = vec4(aPos.x / uScreen.x * 2.0 - 1.0, 1.0 - aPos.y / uScreen.y * 2.0, 0.0, 1.0); }
)";
static const char* FS2 = R"(#version 330 core
in vec4 vCol;
out vec4 FragColor;
void main(){ FragColor = vCol; }
)";

static GLuint compile(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(s, 1024, nullptr, log); std::fprintf(stderr, "Shader error:\n%s\n", log); }
    return s;
}
static GLuint makeProgram(const char* vsSrc, const char* fsSrc) {
    GLuint v = compile(GL_VERTEX_SHADER, vsSrc), f = compile(GL_FRAGMENT_SHADER, fsSrc);
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char log[1024]; glGetProgramInfoLog(p, 1024, nullptr, log); std::fprintf(stderr, "Link error:\n%s\n", log); }
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

// ---------------------------------------------------------------- meshes
struct Mesh { GLuint vaoT = 0, vaoL = 0; GLsizei nT = 0, nL = 0; };

static Mesh upload(const std::vector<float>& v, const std::vector<unsigned>& tris, const std::vector<unsigned>& lines) {
    Mesh m;
    GLuint vbo; glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * sizeof(float)), v.data(), GL_STATIC_DRAW);
    auto make = [&](const std::vector<unsigned>& idx) {
        GLuint vao, ebo;
        glGenVertexArrays(1, &vao); glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (const void*)0);
        glGenBuffers(1, &ebo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(idx.size() * sizeof(unsigned)), idx.data(), GL_STATIC_DRAW);
        return vao;
    };
    m.vaoT = make(tris);  m.nT = (GLsizei)tris.size();
    m.vaoL = make(lines); m.nL = (GLsizei)lines.size();
    glBindVertexArray(0);
    return m;
}

static const float PI = 3.14159265358979f;

// unit cube centred on origin
static Mesh makeCube() {
    std::vector<float> v; std::vector<unsigned> t, l;
    for (int i = 0; i < 8; ++i) { v.push_back(i & 1 ? .5f : -.5f); v.push_back(i & 2 ? .5f : -.5f); v.push_back(i & 4 ? .5f : -.5f); }
    const unsigned q[6][4] = {{0,2,6,4},{1,3,7,5},{0,1,5,4},{2,3,7,6},{0,1,3,2},{4,5,7,6}};
    for (auto& f : q) { unsigned a[6] = {f[0], f[1], f[2], f[0], f[2], f[3]}; t.insert(t.end(), a, a + 6); }
    for (unsigned i = 0; i < 8; ++i) for (unsigned b : {1u, 2u, 4u}) if (!(i & b)) { l.push_back(i); l.push_back(i | b); }
    return upload(v, t, l);
}

// cylinder, axis Y, radius 0.5, height 1, centred
static Mesh makeCylinder(int seg = 24) {
    std::vector<float> v; std::vector<unsigned> t, l;
    for (int k = 0; k < 2; ++k) for (int i = 0; i < seg; ++i) {
        float a = 2 * PI * i / seg;
        v.push_back(.5f * std::cos(a)); v.push_back(k ? .5f : -.5f); v.push_back(.5f * std::sin(a));
    }
    unsigned cb = 2 * seg, ct = 2 * seg + 1;
    v.insert(v.end(), {0, -.5f, 0, 0, .5f, 0});
    for (int i = 0; i < seg; ++i) {
        unsigned j = (i + 1) % seg, b0 = i, b1 = j, t0 = seg + i, t1 = seg + j;
        unsigned a[] = {b0, b1, t1, b0, t1, t0, cb, b1, b0, ct, t0, t1};
        t.insert(t.end(), a, a + 12);
        l.insert(l.end(), {b0, b1, t0, t1});
        if (i % 4 == 0) l.insert(l.end(), {b0, t0, cb, b0, ct, t0});   // side line + spokes (make rotation visible)
    }
    return upload(v, t, l);
}

// cone, base on y=0 (radius 0.5), apex at y=1
static Mesh makeCone(int seg = 20) {
    std::vector<float> v; std::vector<unsigned> t, l;
    for (int i = 0; i < seg; ++i) { float a = 2 * PI * i / seg; v.push_back(.5f * std::cos(a)); v.push_back(0); v.push_back(.5f * std::sin(a)); }
    v.insert(v.end(), {0, 1, 0, 0, 0, 0});
    unsigned apex = seg, c = seg + 1;
    for (int i = 0; i < seg; ++i) {
        unsigned j = (i + 1) % seg;
        t.insert(t.end(), {(unsigned)i, (unsigned)j, apex, c, (unsigned)j, (unsigned)i});
        l.insert(l.end(), {(unsigned)i, (unsigned)j});
        if (i % 4 == 0) l.insert(l.end(), {(unsigned)i, apex});
    }
    return upload(v, t, l);
}

// sphere radius 0.5
static Mesh makeSphere(int st = 12, int sl = 20) {
    std::vector<float> v; std::vector<unsigned> t, l;
    for (int s = 0; s <= st; ++s) for (int k = 0; k <= sl; ++k) {
        float p = PI * s / st, a = 2 * PI * k / sl;
        v.push_back(.5f * std::sin(p) * std::cos(a)); v.push_back(.5f * std::cos(p)); v.push_back(.5f * std::sin(p) * std::sin(a));
    }
    for (int s = 0; s < st; ++s) for (int k = 0; k < sl; ++k) {
        unsigned a = s * (sl + 1) + k, b = a + 1, c = a + sl + 1, d = c + 1;
        t.insert(t.end(), {a, c, b, b, c, d});
        l.insert(l.end(), {a, b, a, c});
    }
    return upload(v, t, l);
}

// ground grid (lines only), spacing 10
static Mesh makeGrid(float hx, float hz, float step) {
    std::vector<float> v; std::vector<unsigned> l; unsigned n = 0;
    for (float x = -hx; x <= hx + 0.01f; x += step) { v.insert(v.end(), {x, 0, -hz, x, 0, hz}); l.push_back(n++); l.push_back(n++); }
    for (float z = -hz; z <= hz + 0.01f; z += step) { v.insert(v.end(), {-hx, 0, z, hx, 0, z}); l.push_back(n++); l.push_back(n++); }
    return upload(v, {}, l);
}

// ---------------------------------------------------------------- track (oval)
static const float A = 32.f, B = 20.f, ROAD_W = 8.f;
struct Frame { vec3 p, t, l; float yaw; };
static Frame frameAt(float th) {
    vec3 p(A * std::cos(th), 0, B * std::sin(th));
    vec3 t = glm::normalize(vec3(-A * std::sin(th), 0, B * std::cos(th)));
    return {p, t, vec3(-t.z, 0, t.x), std::atan2(-t.z, t.x)};
}


// ---------------------------------------------------------------- tiny 5x7 bitmap font for the HUD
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
    {'K', {"X...X", "X..X.", "X.X..", "XX...", "X.X..", "X..X.", "X...X"}},
    {'L', {"X....", "X....", "X....", "X....", "X....", "X....", "XXXXX"}},
    {'M', {"X...X", "XX.XX", "X.X.X", "X.X.X", "X...X", "X...X", "X...X"}},
    {'N', {"X...X", "XX..X", "X.X.X", "X..XX", "X...X", "X...X", "X...X"}},
    {'O', {".XXX.", "X...X", "X...X", "X...X", "X...X", "X...X", ".XXX."}},
    {'P', {"XXXX.", "X...X", "X...X", "XXXX.", "X....", "X....", "X...."}},
    {'R', {"XXXX.", "X...X", "X...X", "XXXX.", "X.X..", "X..X.", "X...X"}},
    {'S', {".XXXX", "X....", "X....", ".XXX.", "....X", "....X", "XXXX."}},
    {'T', {"XXXXX", "..X..", "..X..", "..X..", "..X..", "..X..", "..X.."}},
    {'U', {"X...X", "X...X", "X...X", "X...X", "X...X", "X...X", ".XXX."}},
    {'V', {"X...X", "X...X", "X...X", "X...X", "X...X", ".X.X.", "..X.."}},
    {'W', {"X...X", "X...X", "X...X", "X.X.X", "X.X.X", "XX.XX", "X...X"}},
    {'X', {"X...X", "X...X", ".X.X.", "..X..", ".X.X.", "X...X", "X...X"}},
    {'Y', {"X...X", "X...X", ".X.X.", "..X..", "..X..", "..X..", "..X.."}},
    {':', {".....", "..X..", "..X..", ".....", "..X..", "..X..", "....."}},
    {'.', {".....", ".....", ".....", ".....", ".....", ".XX..", ".XX.."}},
    {'/', {"....X", "....X", "...X.", "..X..", ".X...", "X....", "X...."}},
    {'!', {"..X..", "..X..", "..X..", "..X..", "..X..", ".....", "..X.."}},
    {'-', {".....", ".....", ".....", "XXXXX", ".....", ".....", "....."}},
};

static std::vector<float> hv;   // HUD vertex batch: x y r g b a
static void hudRect(float x, float y, float w, float h, float r, float g, float b, float a = 1.f) {
    const float q[6][2] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y}, {x + w, y + h}, {x, y + h}};
    for (auto& p : q) hv.insert(hv.end(), {p[0], p[1], r, g, b, a});
}
static const Glyph* findGlyph(char c) {
    c = (char)std::toupper((unsigned char)c);
    for (auto& g : FONT) if (g.c == c) return &g;
    return nullptr;
}
static void hudText(const std::string& s, float x, float y, float px, float r, float g, float b, float a = 1.f) {
    for (char c : s) {
        if (const Glyph* gl = findGlyph(c))
            for (int row = 0; row < 7; ++row) for (int col = 0; col < 5; ++col)
                if (gl->r[row][col] == 'X') hudRect(x + col * px, y + row * px, px, px, r, g, b, a);
        x += 6 * px;
    }
}
static float hudW(const std::string& s, float px) { return s.empty() ? 0.f : (s.size() * 6 - 1) * px; }

// ---------------------------------------------------------------- track queries
static const int NSEG = 72;
struct Near { int idx; float t; glm::vec2 q; float dist; };
static std::vector<glm::vec2> segA, segB;   // centre-line segments (x,z)
static Near nearestOnTrack(glm::vec2 pt) {
    Near best{0, 0.f, glm::vec2(0.f), 1e9f};
    for (int i = 0; i < (int)segA.size(); ++i) {
        glm::vec2 a = segA[i], ab = segB[i] - a;
        float t = glm::clamp(glm::dot(pt - a, ab) / glm::dot(ab, ab), 0.f, 1.f);
        glm::vec2 q = a + ab * t;
        float d = glm::length(pt - q);
        if (d < best.dist) best = Near{i, t, q, d};
    }
    return best;
}
static float wrapPi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }

// ---------------------------------------------------------------- input state
enum class CamMode { Follow, Free, Top };
static CamMode camMode = CamMode::Follow;
static vec3 freePos(0, 16, 58);
static float freeYaw = -90.f, freePitch = -22.f, camSpeed = 14.f;
static bool firstMouse = true, paused = false, wantReset = false, snapCam = true;
static double lastX = 0, lastY = 0;

static void applyCursor(GLFWwindow* w) {
    glfwSetInputMode(w, GLFW_CURSOR, camMode == CamMode::Free ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    firstMouse = true;
}
static void onMouse(GLFWwindow*, double x, double y) {
    if (camMode != CamMode::Free || paused) return;
    if (firstMouse) { lastX = x; lastY = y; firstMouse = false; }
    freeYaw += (float)(x - lastX) * 0.1f;
    freePitch = std::clamp(freePitch + (float)(lastY - y) * 0.1f, -89.f, 89.f);
    lastX = x; lastY = y;
}
static void onScroll(GLFWwindow*, double, double dy) { camSpeed = std::clamp(camSpeed + (float)dy * 2.f, 3.f, 80.f); }
static void onKey(GLFWwindow* w, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) paused = !paused;
    if (key == GLFW_KEY_X && paused) glfwSetWindowShouldClose(w, GLFW_TRUE);
    if (key == GLFW_KEY_R) wantReset = true;
    if (key == GLFW_KEY_C) {
        camMode = camMode == CamMode::Follow ? CamMode::Free : camMode == CamMode::Free ? CamMode::Top : CamMode::Follow;
        if (camMode == CamMode::Follow) snapCam = true;
        applyCursor(w);
    }
}

// ---------------------------------------------------------------- main
struct Obj { const Mesh* m; mat4 model; vec3 col; bool edges; };
enum class State { Countdown, Racing, Finished };

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    GLFWwindow* win = glfwCreateWindow(1280, 720, "Mini Racing Game - J3", nullptr, nullptr);
    if (!win) { std::fprintf(stderr, "Window creation failed\n"); glfwTerminate(); return 1; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    loadGL();
    glfwSetCursorPosCallback(win, onMouse);
    glfwSetScrollCallback(win, onScroll);
    glfwSetKeyCallback(win, onKey);
    applyCursor(win);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.f, 1.f);
    GLuint prog = makeProgram(VS, FS), prog2 = makeProgram(VS2, FS2);
    GLint uMVP = glGetUniformLocation(prog, "uMVP"), uCol = glGetUniformLocation(prog, "uColor");
    GLint uScr = glGetUniformLocation(prog2, "uScreen");

    // HUD buffers
    GLuint hudVao, hudVbo;
    glGenVertexArrays(1, &hudVao); glBindVertexArray(hudVao);
    glGenBuffers(1, &hudVbo); glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (const void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (const void*)(2 * sizeof(float)));
    glBindVertexArray(0);

    Mesh cube = makeCube(), cyl = makeCylinder(), cone = makeCone(), sph = makeSphere(), grid = makeGrid(80, 60, 10);

    // ---- static scene (same as J2) + collision data
    std::vector<Obj> scene;
    std::vector<vec3> obstacles;   // (x, z, radius)
    auto place = [&](const Mesh& m, vec3 pos, float rotY, vec3 sc, vec3 col, bool edges = true) {
        mat4 M = glm::translate(mat4(1.f), pos);
        M = glm::rotate(M, rotY, vec3(0, 1, 0));
        M = glm::scale(M, sc);
        scene.push_back({&m, M, col, edges});
    };

    // ---- palette (J4 colour pass)
    const vec3 GRASS(0.18f, 0.42f, 0.18f), ASPH0(0.20f, 0.20f, 0.23f), ASPH1(0.25f, 0.25f, 0.28f);
    const vec3 KERB_R(0.85f, 0.12f, 0.12f), KERB_W(0.95f, 0.95f, 0.95f);
    const vec3 WALL0(0.72f, 0.72f, 0.75f), WALL1(0.52f, 0.54f, 0.60f);
    const vec3 POLE(0.30f, 0.30f, 0.34f), LAMP(1.00f, 0.88f, 0.45f);
    const vec3 CONE(1.00f, 0.45f, 0.05f), CRATE(0.60f, 0.40f, 0.20f), SIGN(0.12f, 0.40f, 0.85f);
    const vec3 GATE(0.85f, 0.10f, 0.10f), WHITE(0.95f);

    place(cube, vec3(0, -0.1f, 0), 0, vec3(160, 0.2f, 120), GRASS, false);

    segA.resize(NSEG); segB.resize(NSEG);
    for (int i = 0; i < NSEG; ++i) {
        vec3 p0 = frameAt(2 * PI * i / NSEG).p, p1 = frameAt(2 * PI * (i + 1) / NSEG).p;
        segA[i] = glm::vec2(p0.x, p0.z); segB[i] = glm::vec2(p1.x, p1.z);
        vec3 d = p1 - p0; float len = glm::length(d); vec3 t = d / len;
        vec3 mid = (p0 + p1) * 0.5f, l(-t.z, 0, t.x);
        float ry = std::atan2(-t.z, t.x);
        place(cube, mid + vec3(0, 0.05f, 0), ry, vec3(len * 1.02f, 0.1f, ROAD_W), i % 2 ? ASPH0 : ASPH1);
        for (int s = -1; s <= 1; s += 2) {
            place(cube, mid + l * (float)s * (ROAD_W / 2 + 0.3f) + vec3(0, 0.15f, 0), ry, vec3(len * 1.02f, 0.3f, 0.6f), i % 2 ? KERB_W : KERB_R);
            place(cube, mid + l * (float)s * 6.2f + vec3(0, 0.6f, 0), ry, vec3(len * 1.05f, 1.2f, 0.4f), (i % 4 < 2) ? WALL1 : WALL0);
        }
        if (i % 6 == 0) {
            float s = glm::dot(l, mid) > 0 ? 1.f : -1.f;
            vec3 base = mid + l * s * 8.f;
            place(cyl, base + vec3(0, 3.f, 0), 0, vec3(0.25f, 6.f, 0.25f), POLE);
            place(sph, base + vec3(0, 6.3f, 0), 0, vec3(0.9f), LAMP);
        }
    }
    {
        Frame f = frameAt(0);
        place(cube, f.p + vec3(0, 0.11f, 0), f.yaw, vec3(0.8f, 0.02f, ROAD_W), WHITE);
        for (int s = -1; s <= 1; s += 2) {
            vec3 pp = f.p + f.l * (float)s * 5.4f;
            place(cyl, pp + vec3(0, 3.f, 0), 0, vec3(0.3f, 6.f, 0.3f), POLE);
            obstacles.push_back(vec3(pp.x, pp.z, 0.2f));
        }
        place(cube, f.p + vec3(0, 6.3f, 0), f.yaw, vec3(1.0f, 1.2f, 11.f), GATE);
    }
    const float coneTh[] = {0.45f, 0.75f, 1.05f, 1.35f, 3.4f, 3.7f, 4.0f, 5.2f, 5.5f};
    for (int i = 0; i < 9; ++i) {
        Frame f = frameAt(coneTh[i]);
        vec3 pp = f.p + f.l * (i % 2 ? 2.2f : -2.2f);
        place(cone, pp + vec3(0, 0.1f, 0), 0, vec3(0.9f, 1.2f, 0.9f), CONE);
        obstacles.push_back(vec3(pp.x, pp.z, 0.5f));
    }
    const float crateTh[] = {2.2f, 4.7f};
    for (int i = 0; i < 2; ++i) {
        Frame f = frameAt(crateTh[i]);
        vec3 pp = f.p + f.l * (i ? 1.8f : -1.8f);
        place(cube, pp + vec3(0, 0.8f, 0), f.yaw, vec3(1.4f), CRATE);
        obstacles.push_back(vec3(pp.x, pp.z, 0.9f));
    }
    const float signTh[] = {0.3f + PI / 2, 2.6f + PI, 5.9f};
    for (float th : signTh) {
        Frame f = frameAt(th);
        vec3 c = f.p + f.l * (glm::dot(f.l, f.p) > 0 ? 1.f : -1.f) * 9.5f;
        for (int s = -1; s <= 1; s += 2) place(cyl, c + f.t * (float)s * 1.8f + vec3(0, 1.75f, 0), 0, vec3(0.2f, 3.5f, 0.2f), POLE);
        place(cube, c + vec3(0, 3.6f, 0), f.yaw, vec3(4.f, 1.5f, 0.2f), SIGN);
    }

    // ---- game state
    const int   LAPS = 5;   // change here for a shorter/longer race
    const float VMAX = 22.f, WALL_LIMIT = 5.15f, CAR_R = 0.85f, WHEEL_BASE = 2.2f;
    glm::vec2 carPos(0.f); float carYaw = 0, v = 0, steer = 0, wheelSpin = 0;
    State state = State::Countdown;
    float cdT = 3.f, goShow = 0, raceTime = 0, lapStart = 0, bestLap = -1, totalTime = 0, prevP = 0;
    int lapsDone = 0; bool passedHalf = false, startCrossed = false;
    float camHeading = 0; vec3 followPos(0.f);

    auto resetRace = [&]() {
        Frame f = frameAt(-0.12f);
        carPos = glm::vec2(f.p.x, f.p.z); carYaw = f.yaw; v = 0; steer = 0; wheelSpin = 0;
        state = State::Countdown; cdT = 3.f; goShow = 0; raceTime = 0; lapStart = 0; bestLap = -1; totalTime = 0;
        lapsDone = 0; passedHalf = false; startCrossed = false;
        Near n = nearestOnTrack(carPos); prevP = n.idx + n.t;
        snapCam = true;
    };
    resetRace();

    double last = glfwGetTime(), fpsT = 0; int frames = 0;
    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();
        double now = glfwGetTime();
        float rawDt = std::min((float)(now - last), 0.1f);
        last = now;
        float dt = paused ? 0.f : rawDt;   // delta time used by the simulation
        fpsT += rawDt; ++frames;
        if (fpsT >= 0.5) {
            char title[128]; std::snprintf(title, sizeof title, "Mini Racing Game - J3 | %.0f FPS | dt %.1f ms", frames / fpsT, rawDt * 1000);
            glfwSetWindowTitle(win, title); fpsT = 0; frames = 0;
        }
        if (wantReset) { resetRace(); wantReset = false; paused = false; }

        auto down = [&](int k) { return glfwGetKey(win, k) == GLFW_PRESS; };

        // ---- game flow
        if (state == State::Countdown) { cdT -= dt; if (cdT <= 0) { state = State::Racing; goShow = 0.9f; raceTime = 0; } }
        else if (state == State::Racing) raceTime += dt;
        if (goShow > 0) goShow -= dt;

        // ---- car input (WASD keys = ZQSD on AZERTY, same physical keys) / arrows
        bool drive = state == State::Racing && camMode != CamMode::Free;
        bool up = drive && (down(GLFW_KEY_W) || down(GLFW_KEY_UP));
        bool dn = drive && (down(GLFW_KEY_S) || down(GLFW_KEY_DOWN));
        float steerIn = 0.f;
        if (drive && (down(GLFW_KEY_A) || down(GLFW_KEY_LEFT)))  steerIn += 1.f;
        if (drive && (down(GLFW_KEY_D) || down(GLFW_KEY_RIGHT))) steerIn -= 1.f;

        // ---- car physics (arcade bicycle model)
        float sdt = std::min(dt, 0.05f);
        if (sdt > 0) {
            float acc = 0.f;
            if (up) acc = v >= 0 ? 14.f * (1.f - v / VMAX) : 25.f;
            else if (dn) acc = v > 0 ? -26.f : (v > -6.f ? -8.f : 0.f);
            else if (v != 0.f) {   // coasting drag
                float dec = (4.f + 0.15f * std::fabs(v)) * sdt;
                v = std::fabs(v) <= dec ? 0.f : v - (v > 0 ? dec : -dec);
            }
            v = std::clamp(v + acc * sdt, -6.f, VMAX);

            float steerMax = 0.55f / (1.f + 0.09f * std::fabs(v));   // less steering at high speed
            float target = steerIn * steerMax, rate = 3.5f * sdt;
            steer += std::clamp(target - steer, -rate, rate);
            carYaw += v / WHEEL_BASE * std::tan(steer) * sdt;
            carYaw = wrapPi(carYaw);
            glm::vec2 fwd(std::cos(carYaw), -std::sin(carYaw));
            carPos += fwd * v * sdt;
            wheelSpin += v * sdt / 0.4f;

            // ---- collisions: two circles (front / rear) vs walls and obstacles
            bool hitWall = false, hitObj = false;
            for (int it = 0; it < 2; ++it) {
                glm::vec2 f2(std::cos(carYaw), -std::sin(carYaw));
                glm::vec2 pts[2] = {carPos + f2 * 1.0f, carPos - f2 * 1.0f};
                for (auto& pt : pts) {
                    Near n = nearestOnTrack(pt);
                    if (n.dist > WALL_LIMIT) {
                        glm::vec2 outDir = (pt - n.q) / n.dist;
                        carPos -= outDir * (n.dist - WALL_LIMIT);
                        hitWall = true;
                    }
                    for (auto& o : obstacles) {
                        glm::vec2 d = pt - glm::vec2(o.x, o.y);
                        float dist = glm::length(d), minD = CAR_R + o.z;
                        if (dist < minD && dist > 1e-4f) { carPos += d / dist * (minD - dist); hitObj = true; }
                    }
                }
            }
            if (hitWall) v *= std::exp(-3.f * sdt);
            if (hitObj) v *= std::fabs(v) > 2.f ? 0.6f : 0.95f;

            // ---- lap logic (progress along the centre line)
            Near n = nearestOnTrack(carPos);
            float p = n.idx + n.t;
            if (state == State::Racing) {
                if (prevP < NSEG * 0.5f && p >= NSEG * 0.5f && p - prevP < NSEG * 0.25f) passedHalf = true;
                if (prevP > NSEG * 0.75f && p < NSEG * 0.25f) {   // forward crossing of the start line
                    if (!startCrossed) { startCrossed = true; lapStart = raceTime; }
                    else if (passedHalf) {
                        float lt = raceTime - lapStart;
                        bestLap = bestLap < 0 ? lt : std::min(bestLap, lt);
                        lapStart = raceTime; passedHalf = false; ++lapsDone;
                        if (lapsDone >= LAPS) { state = State::Finished; totalTime = raceTime; }
                    }
                }
            }
            prevP = p;
        }

        // ---- camera
        int w, h; glfwGetFramebufferSize(win, &w, &h);
        if (h == 0) h = 1;
        glm::vec2 fw2(std::cos(carYaw), -std::sin(carYaw));
        vec3 carP3(carPos.x, 0, carPos.y), up3(0, 1, 0);
        mat4 view(1.f); vec3 camPosNow(0.f);
        if (camMode == CamMode::Follow) {
            vec3 camDir(std::cos(camHeading), 0, -std::sin(camHeading));
            vec3 targetPos = carP3 - camDir * 9.f + vec3(0, 4.5f, 0);
            if (snapCam) { camHeading = carYaw; camDir = vec3(std::cos(camHeading), 0, -std::sin(camHeading)); targetPos = carP3 - camDir * 9.f + vec3(0, 4.5f, 0); followPos = targetPos; snapCam = false; }
            camHeading += wrapPi(carYaw - camHeading) * (1.f - std::exp(-4.f * rawDt));
            followPos += (targetPos - followPos) * (1.f - std::exp(-8.f * rawDt));
            vec3 lookTarget = carP3 + vec3(fw2.x, 0, fw2.y) * 4.f + vec3(0, 1.2f, 0);
            camPosNow = followPos;
            view = glm::lookAt(followPos, lookTarget, up3);
        } else if (camMode == CamMode::Top) {
            camPosNow = vec3(0, 120, 25);
            view = glm::lookAt(camPosNow, vec3(0, 0, 0), up3);
        } else {
            vec3 front(std::cos(glm::radians(freeYaw)) * std::cos(glm::radians(freePitch)), std::sin(glm::radians(freePitch)), std::sin(glm::radians(freeYaw)) * std::cos(glm::radians(freePitch)));
            front = glm::normalize(front);
            vec3 right = glm::normalize(glm::cross(front, up3));
            float mv = camSpeed * rawDt * (down(GLFW_KEY_LEFT_SHIFT) ? 3.f : 1.f);
            if (!paused) {
                if (down(GLFW_KEY_W) || down(GLFW_KEY_UP))    freePos += front * mv;
                if (down(GLFW_KEY_S) || down(GLFW_KEY_DOWN))  freePos -= front * mv;
                if (down(GLFW_KEY_D) || down(GLFW_KEY_RIGHT)) freePos += right * mv;
                if (down(GLFW_KEY_A) || down(GLFW_KEY_LEFT))  freePos -= right * mv;
                if (down(GLFW_KEY_SPACE))        freePos.y += mv;
                if (down(GLFW_KEY_LEFT_CONTROL)) freePos.y -= mv;
            }
            camPosNow = freePos;
            view = glm::lookAt(freePos, freePos + front, up3);
        }

        // ---- render 3D
        glViewport(0, 0, w, h);
        glClearColor(0.53f, 0.74f, 0.92f, 1.f);   // sky
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(prog);
        mat4 VP = glm::perspective(glm::radians(60.f), (float)w / h, 0.1f, 400.f) * view;

        auto draw = [&](const Mesh& m, const mat4& model, vec3 col, bool edges) {
            glUniformMatrix4fv(uMVP, 1, GL_FALSE, glm::value_ptr(VP * model));
            glUniform3f(uCol, col.r, col.g, col.b);
            glBindVertexArray(m.vaoT);
            glDrawElements(GL_TRIANGLES, m.nT, GL_UNSIGNED_INT, nullptr);
            if (edges) {
                float lum = 0.299f * col.r + 0.587f * col.g + 0.114f * col.b;
                float e = lum < 0.2f ? 0.45f : 0.04f;   // dark objects get light edges, others dark edges
                glUniform3f(uCol, e, e, e);
                glBindVertexArray(m.vaoL);
                glDrawElements(GL_LINES, m.nL, GL_UNSIGNED_INT, nullptr);
            }
        };
        for (auto& o : scene) draw(*o.m, o.model, o.col, o.edges);

        glUniformMatrix4fv(uMVP, 1, GL_FALSE, glm::value_ptr(VP * glm::translate(mat4(1.f), vec3(0, 0.004f, 0))));
        glUniform3f(uCol, 0.13f, 0.30f, 0.13f);
        glBindVertexArray(grid.vaoL);
        glDrawElements(GL_LINES, grid.nL, GL_UNSIGNED_INT, nullptr);

        // car: parent matrix -> chassis, cabin, 4 wheels
        mat4 carM = glm::rotate(glm::translate(mat4(1.f), vec3(carPos.x, 0.1f, carPos.y)), carYaw, vec3(0, 1, 0));
        draw(cube, glm::scale(glm::translate(carM, vec3(0, 0.6f, 0)), vec3(3.4f, 0.6f, 1.7f)), vec3(0.80f, 0.08f, 0.08f), true);
        draw(cube, glm::scale(glm::translate(carM, vec3(-0.2f, 1.15f, 0)), vec3(1.7f, 0.5f, 1.35f)), vec3(0.15f, 0.22f, 0.32f), true);
        for (int fx = -1; fx <= 1; fx += 2) for (int fz = -1; fz <= 1; fz += 2) {
            mat4 W = glm::translate(carM, vec3(fx * 1.1f, 0.4f, fz * 0.95f));
            if (fx > 0) W = glm::rotate(W, steer, vec3(0, 1, 0));   // front wheels follow the steering
            W = glm::rotate(W, -wheelSpin, vec3(0, 0, 1));          // wheels roll with the speed
            W = glm::rotate(W, PI / 2, vec3(1, 0, 0));
            W = glm::scale(W, vec3(0.8f, 0.4f, 0.8f));
            draw(cyl, W, vec3(0.08f), true);
        }

        // ---- HUD (2D, pixel coordinates)
        hv.clear();
        const float u = h / 720.f;
        auto fmt = [](float t) { int cs = (int)(t * 100); char b[24]; std::snprintf(b, sizeof b, "%02d:%02d.%02d", cs / 6000, (cs / 100) % 60, cs % 100); return std::string(b); };
        const float OR[3] = {1.f, 0.55f, 0.1f}, TQ[3] = {0.2f, 0.85f, 0.8f};

        hudRect(20 * u, 20 * u, 320 * u, 118 * u, 0.04f, 0.04f, 0.07f, 0.65f);
        hudRect(20 * u, 20 * u, 6 * u, 118 * u, OR[0], OR[1], OR[2]);
        hudText("TIME " + fmt(raceTime), 42 * u, 34 * u, 3 * u, 1, 1, 1);
        hudText("LAP " + std::to_string(std::min(lapsDone + 1, LAPS)) + "/" + std::to_string(LAPS), 42 * u, 64 * u, 3 * u, OR[0], OR[1], OR[2]);
        hudText("BEST " + (bestLap < 0 ? std::string("--:--.--") : fmt(bestLap)), 42 * u, 94 * u, 3 * u, TQ[0], TQ[1], TQ[2]);

        hudRect(w - 300 * u, h - 150 * u, 280 * u, 130 * u, 0.04f, 0.04f, 0.07f, 0.65f);
        std::string spd = std::to_string((int)(std::fabs(v) * 3.6f));
        hudText(spd, w - 280 * u, h - 135 * u, 9 * u, 1, 1, 1);
        hudText("KM/H", w - 280 * u + hudW(spd, 9 * u) + 16 * u, h - 135 * u + 42 * u, 3 * u, OR[0], OR[1], OR[2]);
        hudRect(w - 280 * u, h - 50 * u, 240 * u, 14 * u, 0.2f, 0.2f, 0.25f);
        hudRect(w - 280 * u, h - 50 * u, 240 * u * std::clamp(std::fabs(v) / VMAX, 0.f, 1.f), 14 * u, TQ[0], TQ[1], TQ[2]);

        hudText("C CAMERA   R RESET   ESC PAUSE", 20 * u, h - 30 * u, 2 * u, 1, 1, 1, 0.7f);
        std::string camName = camMode == CamMode::Follow ? "FOLLOW CAM" : camMode == CamMode::Free ? "FREE CAM" : "TOP VIEW";
        hudText(camName, w - 20 * u - hudW(camName, 2.5f * u), 24 * u, 2.5f * u, 1, 1, 1, 0.8f);

        auto center = [&](const std::string& s, float y, float px, const float* c) { hudText(s, (w - hudW(s, px)) / 2, y, px, c[0], c[1], c[2]); };
        const float WH[3] = {1, 1, 1};
        if (state == State::Countdown) center(std::to_string((int)std::ceil(cdT)), h * 0.30f, 20 * u, OR);
        else if (goShow > 0) center("GO!", h * 0.30f, 16 * u, TQ);
        if (state == State::Finished) {
            hudRect(0, 0, (float)w, (float)h, 0, 0, 0, 0.55f);
            center("FINISH", h * 0.22f, 12 * u, OR);
            center("TOTAL TIME " + fmt(totalTime), h * 0.50f, 5 * u, WH);
            center("BEST LAP " + fmt(bestLap), h * 0.60f, 4 * u, TQ);
            center("PRESS R TO RESTART", h * 0.76f, 3 * u, WH);
        }
        if (paused) {
            hudRect(0, 0, (float)w, (float)h, 0, 0, 0, 0.6f);
            center("PAUSED", h * 0.30f, 10 * u, OR);
            center("ESC RESUME", h * 0.55f, 3 * u, WH);
            center("R RESTART", h * 0.62f, 3 * u, WH);
            center("X EXIT", h * 0.69f, 3 * u, WH);
        }

        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(prog2);
        glUniform2f(uScr, (float)w, (float)h);
        glBindVertexArray(hudVao);
        glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(hv.size() * sizeof(float)), hv.data(), GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(hv.size() / 6));
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);

        glBindVertexArray(0);
        glfwSwapBuffers(win);
    }
    glfwTerminate();
    return 0;
}
