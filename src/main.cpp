// Mini Racing Scene - OpenGL 3.3 Core / C++17
// Modular architecture: Scene, SceneNode, Camera, Track, Car, Model (Assimp),
// Texture (stb_image + mipmaps), Skybox, ShadowMap, PostProcessor, InstancedGrass, HUD.
#define GLFW_INCLUDE_NONE
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Scene.h"
#include <algorithm>
#include <cstdio>

struct AppState {
    Scene scene;
    bool paused = false;
    bool wantReset = false;
    bool firstMouse = true;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
    int winW = 1280;
    int winH = 720;
};

static void applyCursorMode(GLFWwindow* win, AppState& app) {
    bool capture = (app.scene.camera.mode == CamMode::Free) && !app.paused;
    glfwSetInputMode(win, GLFW_CURSOR, capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    app.firstMouse = true;
}

static void onFramebufferSize(GLFWwindow*, int w, int h) {
    if (w > 0 && h > 0) glViewport(0, 0, w, h);
}

static void onMouseMove(GLFWwindow* win, double x, double y) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(win));
    if (!app || app->paused) return;

    CamMode mode = app->scene.camera.mode;
    if (mode == CamMode::Free || (mode == CamMode::Orbital && glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)) {
        if (app->firstMouse) {
            app->lastMouseX = x;
            app->lastMouseY = y;
            app->firstMouse = false;
        }
        float dx = static_cast<float>(x - app->lastMouseX);
        float dy = static_cast<float>(app->lastMouseY - y);
        app->scene.camera.onMouseMove(dx, dy);
        app->lastMouseX = x;
        app->lastMouseY = y;
    } else {
        app->firstMouse = true;
    }
}

static void onMouseButton(GLFWwindow* win, int button, int action, int) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(win));
    if (!app || app->paused) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && app->scene.camera.mode != CamMode::Free) {
        double mx = 0.0, my = 0.0;
        glfwGetCursorPos(win, &mx, &my);
        glfwGetFramebufferSize(win, &app->winW, &app->winH);
        app->scene.tryPickAtScreenPos(mx, my, app->winW, app->winH);
    }
}

static void onScroll(GLFWwindow* win, double, double dy) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(win));
    if (app) app->scene.camera.onScroll(static_cast<float>(dy));
}

static void onKey(GLFWwindow* win, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(win));
    if (!app) return;

    if (key == GLFW_KEY_ESCAPE) {
        app->paused = !app->paused;
        applyCursorMode(win, *app);
    } else if (key == GLFW_KEY_X && app->paused) {
        glfwSetWindowShouldClose(win, GLFW_TRUE);
    } else if (key == GLFW_KEY_R) {
        app->wantReset = true;
    } else if (key == GLFW_KEY_C) {
        app->scene.camera.cycleMode();
        applyCursorMode(win, *app);
    } else if (key == GLFW_KEY_T) {
        app->scene.cycleTimeOfDay();
    } else if (key == GLFW_KEY_L) {
        app->scene.toggleLights();
    } else if (key == GLFW_KEY_E) {
        app->scene.toggleGate();
    } else if (key == GLFW_KEY_F) {
        app->scene.toggleFog();
    } else if (key == GLFW_KEY_LEFT_BRACKET) {
        app->scene.adjustFogDensity(-0.002f);
    } else if (key == GLFW_KEY_RIGHT_BRACKET) {
        app->scene.adjustFogDensity(0.002f);
    } else if (key == GLFW_KEY_O) {
        app->scene.toggleShadows();
    } else if (key == GLFW_KEY_P) {
        app->scene.cyclePostProcess();
    } else if (key == GLFW_KEY_TAB) {
        app->scene.cycleSelection();
    } else if (key == GLFW_KEY_H) {
        Scene::printControlsToConsole();
    }
}

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* win = glfwCreateWindow(1280, 720, "Mini Racing Scene - OpenGL 3.3", nullptr, nullptr);
    if (!win) {
        std::fprintf(stderr, "Window creation failed\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::fprintf(stderr, "Failed to initialize GLAD\n");
        glfwTerminate();
        return 1;
    }

    AppState app;
    glfwGetFramebufferSize(win, &app.winW, &app.winH);
    if (!app.scene.init(app.winW, app.winH)) {
        std::fprintf(stderr, "Scene initialization failed\n");
        glfwTerminate();
        return 1;
    }

    glfwSetWindowUserPointer(win, &app);
    glfwSetFramebufferSizeCallback(win, onFramebufferSize);
    glfwSetCursorPosCallback(win, onMouseMove);
    glfwSetMouseButtonCallback(win, onMouseButton);
    glfwSetScrollCallback(win, onScroll);
    glfwSetKeyCallback(win, onKey);
    applyCursorMode(win, app);

    glEnable(GL_DEPTH_TEST);
    Scene::printControlsToConsole();

    double lastTime = glfwGetTime();
    double fpsTimer = 0.0;
    int frameCount = 0;
    float currentFps = 60.0f;

    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();
        double now = glfwGetTime();
        float rawDt = std::min(static_cast<float>(now - lastTime), 0.1f);
        lastTime = now;
        float dt = app.paused ? 0.0f : rawDt;

        fpsTimer += rawDt;
        ++frameCount;
        if (fpsTimer >= 0.5) {
            currentFps = static_cast<float>(frameCount / fpsTimer);
            char title[128];
            std::snprintf(title, sizeof(title), "Mini Racing Scene | %.0f FPS | dt %.1f ms", currentFps, rawDt * 1000.0f);
            glfwSetWindowTitle(win, title);
            fpsTimer = 0.0;
            frameCount = 0;
        }

        if (app.wantReset) {
            app.scene.car.reset(app.scene.track);
            app.scene.camera.snapFollow = true;
            app.wantReset = false;
            app.paused = false;
            applyCursorMode(win, app);
        }

        auto down = [&](int k) { return glfwGetKey(win, k) == GLFW_PRESS; };
        CamMode camMode = app.scene.camera.mode;
        bool drive = (app.scene.car.state == RaceState::Racing) && (camMode != CamMode::Free);
        bool accel = drive && (down(GLFW_KEY_W) || down(GLFW_KEY_UP));
        bool brake = drive && (down(GLFW_KEY_S) || down(GLFW_KEY_DOWN));
        float steerIn = 0.0f;
        if (drive && (down(GLFW_KEY_A) || down(GLFW_KEY_LEFT)))  steerIn += 1.0f;
        if (drive && (down(GLFW_KEY_D) || down(GLFW_KEY_RIGHT))) steerIn -= 1.0f;

        bool camFwd   = !app.paused && (down(GLFW_KEY_W) || down(GLFW_KEY_UP));
        bool camBack  = !app.paused && (down(GLFW_KEY_S) || down(GLFW_KEY_DOWN));
        bool camLeft  = !app.paused && (down(GLFW_KEY_A) || down(GLFW_KEY_LEFT));
        bool camRight = !app.paused && (down(GLFW_KEY_D) || down(GLFW_KEY_RIGHT));
        bool camUp    = !app.paused && down(GLFW_KEY_SPACE);
        bool camDown  = !app.paused && down(GLFW_KEY_LEFT_CONTROL);
        bool camBoost = !app.paused && down(GLFW_KEY_LEFT_SHIFT);

        app.scene.update(dt, rawDt, accel, brake, steerIn,
                         camFwd, camBack, camLeft, camRight, camUp, camDown, camBoost);

        glfwGetFramebufferSize(win, &app.winW, &app.winH);
        app.scene.render(app.winW, app.winH, currentFps, app.paused);

        glfwSwapBuffers(win);
    }

    app.scene.destroy();
    glfwTerminate();
    return 0;
}
