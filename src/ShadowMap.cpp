#include "ShadowMap.h"
#include <glm/gtc/matrix_transform.hpp>

bool ShadowMap::init() {
    if (!shader.loadFromFiles("shaders/shadow_depth.vert", "shaders/shadow_depth.frag")) {
        return false;
    }

    glGenFramebuffers(1, &fbo);
    glGenTextures(1, &depthTex);
    glBindTexture(GL_TEXTURE_2D, depthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, WIDTH, HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return true;
}

void ShadowMap::updateLightMatrix(const glm::vec3& lightDir) {
    glm::vec3 dir = glm::normalize(lightDir);
    glm::vec3 lightPos = -dir * 75.0f;
    glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 lightProj = glm::ortho(-52.0f, 52.0f, -42.0f, 42.0f, 1.0f, 160.0f);
    lightSpaceMatrix = lightProj * lightView;
}

void ShadowMap::beginPass() {
    glViewport(0, 0, WIDTH, HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glClear(GL_DEPTH_BUFFER_BIT);
    glCullFace(GL_FRONT);
    shader.use();
    shader.setMat4("uLightSpaceMatrix", lightSpaceMatrix);
}

void ShadowMap::endPass(int winW, int winH) {
    glCullFace(GL_BACK);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, winW, winH);
}

void ShadowMap::destroy() {
    if (depthTex) { glDeleteTextures(1, &depthTex); depthTex = 0; }
    if (fbo) { glDeleteFramebuffers(1, &fbo); fbo = 0; }
    shader.destroy();
}
