#include "Scene.h"
#include "Texture.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>

static constexpr float PI_SCN = 3.14159265358979f;

bool Scene::init(int winW, int winH) {
    if (!phongShader.loadFromFiles("shaders/phong.vert", "shaders/phong.frag")) return false;
    if (!outlineShader.loadFromFiles("shaders/outline.vert", "shaders/outline.frag")) return false;
    if (!skybox.init()) return false;
    if (!shadowMap.init()) return false;
    if (!postProcessor.init(winW, winH)) return false;
    if (!hud.init()) return false;

    track.initSegments();
    if (!instancedGrass.init(track)) return false;

    cubeMesh = Mesh::makeCube();
    cylMesh = Mesh::makeCylinder(24);
    coneMesh = Mesh::makeCone(20);
    sphereMesh = Mesh::makeSphere(14, 22);

    // Load Assimp models (E3)
    grandstandModel.load("assets/models/grandstand.obj");
    marshalTowerModel.load("assets/models/marshal_tower.obj");
    pineTreeModel.load("assets/models/pine_tree.obj");

    // Load textures with mipmaps (E4)
    texAsphaltDiff = TextureLoader::load2D("assets/textures/asphalt_diffuse.png", true);
    texAsphaltSpec = TextureLoader::load2D("assets/textures/asphalt_specular.png", true);
    texGrassDiff   = TextureLoader::load2D("assets/textures/grass_diffuse.png", true);
    texCrateDiff   = TextureLoader::load2D("assets/textures/crate_diffuse.png", true);
    texCrateSpec   = TextureLoader::load2D("assets/textures/crate_specular.png", true);
    texBarrierDiff = TextureLoader::load2D("assets/textures/barrier_diffuse.png", true);
    texKerbDiff    = TextureLoader::load2D("assets/textures/kerb_diffuse.png", true);
    texCheckerDiff = TextureLoader::load2D("assets/textures/checker_diffuse.png", true);
    texSignDiff    = TextureLoader::load2D("assets/textures/sign_diffuse.png", true);
    texCarDiff     = TextureLoader::load2D("assets/textures/car_diffuse.png", true);
    texCarSpec     = TextureLoader::load2D("assets/textures/car_specular.png", true);

    buildSceneGraph();
    car.reset(track);
    camera.snapFollow = true;
    camera.updateFollow(0.0f, car.pos, car.yaw);
    root->updateHierarchy();

    return true;
}

void Scene::buildSceneGraph() {
    root = std::make_unique<SceneNode>("SceneRoot");

    auto addMeshNode = [&](SceneNode* parent, const std::string& name, const Mesh& m,
                           const glm::vec3& pos, float rotY, const glm::vec3& scale,
                           const Material& mat, bool castsShadow = true, bool transparent = false,
                           bool selectable = false, int selectId = -1) -> SceneNode* {
        auto n = std::make_unique<SceneNode>(name);
        n->mesh = &m;
        n->useMaterialOverride = true;
        n->materialOverride = mat;
        n->castsShadow = castsShadow;
        n->transparent = transparent;
        n->selectable = selectable;
        n->selectId = selectId;
        glm::mat4 M = glm::translate(glm::mat4(1.0f), pos);
        M = glm::rotate(M, rotY, glm::vec3(0.0f, 1.0f, 0.0f));
        M = glm::scale(M, scale);
        n->localTransform = M;
        return parent->addChild(std::move(n));
    };

    // 1. Ground plane (textured grass)
    {
        Material grassMat;
        grassMat.diffuseMap = texGrassDiff;
        grassMat.texScale = glm::vec2(24.0f, 18.0f);
        grassMat.shininess = 8.0f;
        addMeshNode(root.get(), "GroundGrass", cubeMesh, glm::vec3(0.0f, -0.1f, 0.0f), 0.0f,
                    glm::vec3(170.0f, 0.2f, 130.0f), grassMat, false);
    }

    // 2. Oval Track (Asphalt + Kerbs + Safety Barriers + Lamp Posts)
    lampLightPositions.clear();
    lampBulbNodes.clear();
    for (int i = 0; i < Track::NSEG; ++i) {
        glm::vec3 p0 = Track::frameAt(2.0f * PI_SCN * i / Track::NSEG).pos;
        glm::vec3 p1 = Track::frameAt(2.0f * PI_SCN * (i + 1) / Track::NSEG).pos;
        glm::vec3 d = p1 - p0;
        float len = glm::length(d);
        glm::vec3 t = d / len;
        glm::vec3 mid = (p0 + p1) * 0.5f;
        glm::vec3 l(-t.z, 0.0f, t.x);
        float ry = std::atan2(-t.z, t.x);

        Material roadMat;
        roadMat.diffuseMap = texAsphaltDiff;
        roadMat.specularMap = texAsphaltSpec;
        roadMat.colorTint = (i % 2 == 0) ? glm::vec3(1.0f) : glm::vec3(0.93f);
        roadMat.texScale = glm::vec2(1.0f, 1.0f);
        roadMat.shininess = 40.0f;
        addMeshNode(root.get(), "RoadSeg", cubeMesh, mid + glm::vec3(0.0f, 0.05f, 0.0f), ry,
                    glm::vec3(len * 1.03f, 0.1f, Track::ROAD_W), roadMat, false);

        for (int s = -1; s <= 1; s += 2) {
            Material kerbMat;
            kerbMat.diffuseMap = texKerbDiff;
            kerbMat.shininess = 24.0f;
            addMeshNode(root.get(), "Kerb", cubeMesh,
                        mid + l * static_cast<float>(s) * (Track::ROAD_W * 0.5f + 0.3f) + glm::vec3(0.0f, 0.15f, 0.0f),
                        ry, glm::vec3(len * 1.03f, 0.3f, 0.6f), kerbMat);

            Material wallMat;
            wallMat.diffuseMap = texBarrierDiff;
            wallMat.shininess = 32.0f;
            addMeshNode(root.get(), "Barrier", cubeMesh,
                        mid + l * static_cast<float>(s) * 6.2f + glm::vec3(0.0f, 0.6f, 0.0f),
                        ry, glm::vec3(len * 1.05f, 1.2f, 0.4f), wallMat);
        }

        // 6 Lamp posts evenly spaced around the track (emitting real Point Lights!)
        if (i % 12 == 0) {
            float s = (glm::dot(l, mid) > 0.0f) ? 1.0f : -1.0f;
            glm::vec3 base = mid + l * s * 8.0f;
            Material poleMat;
            poleMat.colorTint = glm::vec3(0.28f, 0.30f, 0.34f);
            poleMat.shininess = 64.0f;
            addMeshNode(root.get(), "LampPole", cylMesh, base + glm::vec3(0.0f, 3.0f, 0.0f), 0.0f,
                        glm::vec3(0.25f, 6.0f, 0.25f), poleMat);

            Material bulbMat;
            bulbMat.colorTint = glm::vec3(1.0f, 0.92f, 0.65f);
            bulbMat.emissive = glm::vec3(0.95f, 0.85f, 0.45f);
            bulbMat.shininess = 16.0f;
            SceneNode* bulb = addMeshNode(root.get(), "LampBulb", sphereMesh, base + glm::vec3(0.0f, 6.3f, 0.0f),
                                          0.0f, glm::vec3(0.9f), bulbMat, false);
            lampBulbNodes.push_back(bulb);
            lampLightPositions.push_back(base + glm::vec3(0.0f, 6.1f, 0.0f));
        }
    }

    // 3. Start/Finish Line + Gate + Animated Barrier Arm (Selectable id=2)
    {
        TrackFrame f = Track::frameAt(0.0f);
        Material startMat;
        startMat.diffuseMap = texCheckerDiff;
        startMat.texScale = glm::vec2(1.0f, 4.0f);
        startMat.shininess = 24.0f;
        addMeshNode(root.get(), "StartLine", cubeMesh, f.pos + glm::vec3(0.0f, 0.11f, 0.0f), f.yaw,
                    glm::vec3(1.4f, 0.02f, Track::ROAD_W), startMat, false);

        auto gateGroup = std::make_unique<SceneNode>("StartGateGroup");
        gateGroup->localTransform = glm::rotate(
            glm::translate(glm::mat4(1.0f), f.pos),
            f.yaw, glm::vec3(0.0f, 1.0f, 0.0f)
        );
        gateGroup->selectable = true;
        gateGroup->selectId = 2;
        SceneNode* gatePtr = root->addChild(std::move(gateGroup));

        Material poleMat;
        poleMat.colorTint = glm::vec3(0.32f, 0.34f, 0.38f);
        poleMat.shininess = 64.0f;
        for (int s = -1; s <= 1; s += 2) {
            glm::vec3 worldPole = f.pos + f.left * static_cast<float>(s) * 5.4f;
            track.obstacles.push_back({worldPole.x, worldPole.z, 0.25f});
            addMeshNode(gatePtr, "GatePole", cylMesh, glm::vec3(0.0f, 3.0f, static_cast<float>(s) * 5.4f),
                        0.0f, glm::vec3(0.32f, 6.0f, 0.32f), poleMat, true, false, true, 2);
        }

        Material beamMat;
        beamMat.diffuseMap = texCheckerDiff;
        beamMat.colorTint = glm::vec3(0.95f, 0.25f, 0.22f);
        beamMat.texScale = glm::vec2(6.0f, 1.0f);
        beamMat.shininess = 48.0f;
        addMeshNode(gatePtr, "GateBanner", cubeMesh, glm::vec3(0.0f, 6.3f, 0.0f), 0.0f,
                    glm::vec3(1.0f, 1.2f, 11.2f), beamMat, true, false, true, 2);

        // Animated hinged gate arm (E key opens/closes!)
        auto pivot = std::make_unique<SceneNode>("GateArmPivot");
        pivot->localTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.25f, -5.2f));
        pivot->selectable = true;
        pivot->selectId = 2;
        gateArmPivot = gatePtr->addChild(std::move(pivot));

        Material armMat;
        armMat.diffuseMap = texKerbDiff;
        armMat.texScale = glm::vec2(4.0f, 1.0f);
        armMat.shininess = 40.0f;
        addMeshNode(gateArmPivot, "GateArmBar", cubeMesh, glm::vec3(0.0f, 0.0f, 5.2f), 0.0f,
                    glm::vec3(0.20f, 0.22f, 10.2f), armMat, true, false, true, 2);
    }

    // 4. Traffic Cones
    const float coneTh[] = {0.45f, 0.75f, 1.05f, 1.35f, 3.4f, 3.7f, 4.0f, 5.2f, 5.5f};
    Material coneMat;
    coneMat.colorTint = glm::vec3(1.0f, 0.45f, 0.05f);
    coneMat.shininess = 48.0f;
    for (int i = 0; i < 9; ++i) {
        TrackFrame f = Track::frameAt(coneTh[i]);
        glm::vec3 pp = f.pos + f.left * (i % 2 ? 2.2f : -2.2f);
        addMeshNode(root.get(), "Cone", coneMesh, pp + glm::vec3(0.0f, 0.1f, 0.0f), 0.0f,
                    glm::vec3(0.9f, 1.2f, 0.9f), coneMat);
        track.obstacles.push_back({pp.x, pp.z, 0.5f});
    }

    // 5. Wooden Crates with Diffuse + Specular Maps (E4, Selectable id=5)
    const float crateTh[] = {2.2f, 4.7f};
    Material crateMat;
    crateMat.diffuseMap = texCrateDiff;
    crateMat.specularMap = texCrateSpec;
    crateMat.shininess = 64.0f;
    for (int i = 0; i < 2; ++i) {
        TrackFrame f = Track::frameAt(crateTh[i]);
        glm::vec3 pp = f.pos + f.left * (i ? 1.8f : -1.8f);
        addMeshNode(root.get(), "WoodenCrate", cubeMesh, pp + glm::vec3(0.0f, 0.8f, 0.0f), f.yaw,
                    glm::vec3(1.4f), crateMat, true, false, i == 0, i == 0 ? 5 : -1);
        track.obstacles.push_back({pp.x, pp.z, 0.9f});
    }

    // 6. Trackside Signs (textured)
    const float signTh[] = {0.3f + PI_SCN * 0.5f, 2.6f + PI_SCN, 5.9f};
    Material signMat;
    signMat.diffuseMap = texSignDiff;
    signMat.shininess = 32.0f;
    Material poleMat2;
    poleMat2.colorTint = glm::vec3(0.32f, 0.34f, 0.38f);
    for (float th : signTh) {
        TrackFrame f = Track::frameAt(th);
        float side = (glm::dot(f.left, f.pos) > 0.0f) ? 1.0f : -1.0f;
        glm::vec3 c = f.pos + f.left * side * 9.5f;
        for (int s = -1; s <= 1; s += 2) {
            addMeshNode(root.get(), "SignPole", cylMesh,
                        c + f.tangent * static_cast<float>(s) * 1.8f + glm::vec3(0.0f, 1.75f, 0.0f),
                        0.0f, glm::vec3(0.2f, 3.5f, 0.2f), poleMat2);
        }
        addMeshNode(root.get(), "SignBoard", cubeMesh, c + glm::vec3(0.0f, 3.6f, 0.0f), f.yaw,
                    glm::vec3(4.0f, 1.5f, 0.2f), signMat);
    }

    // 7. Assimp Model #1: Grandstand along the straight (E3, Selectable id=3)
    {
        auto gs = std::make_unique<SceneNode>("GrandstandModel");
        gs->model = &grandstandModel;
        gs->selectable = true;
        gs->selectId = 3;
        glm::mat4 M = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -29.8f));
        M = glm::rotate(M, PI_SCN, glm::vec3(0.0f, 1.0f, 0.0f));
        M = glm::scale(M, glm::vec3(1.15f));
        gs->localTransform = M;
        root->addChild(std::move(gs));
    }

    // 8. Assimp Model #2: Marshal Tower in the infield + 3-level animated Radar Hierarchy (E3, E6, Selectable id=4)
    {
        auto tower = std::make_unique<SceneNode>("MarshalTowerRoot");
        tower->model = &marshalTowerModel;
        tower->selectable = true;
        tower->selectId = 4;
        tower->localTransform = glm::translate(glm::mat4(1.0f), glm::vec3(-8.0f, 0.0f, 0.0f));
        SceneNode* towerPtr = root->addChild(std::move(tower));

        // Level 2 (Child): Rotating Turret Mast on roof
        auto turret = std::make_unique<SceneNode>("RadarTurretYaw");
        turret->localTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 6.45f, 0.0f));
        radarTurretNode = towerPtr->addChild(std::move(turret));

        Material mastMat;
        mastMat.colorTint = glm::vec3(0.75f, 0.78f, 0.82f);
        mastMat.shininess = 96.0f;
        addMeshNode(radarTurretNode, "TurretMast", cylMesh, glm::vec3(0.0f, 0.45f, 0.0f), 0.0f,
                    glm::vec3(0.18f, 0.9f, 0.18f), mastMat, true, false, true, 4);

        // Level 3 (Grandchild): Spinning Radar Rotor Blades + Beacon!
        auto dish = std::make_unique<SceneNode>("RadarRotorSpin");
        dish->localTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.95f, 0.0f));
        radarDishNode = radarTurretNode->addChild(std::move(dish));

        Material bladeMat;
        bladeMat.colorTint = glm::vec3(0.95f, 0.55f, 0.12f);
        bladeMat.shininess = 64.0f;
        addMeshNode(radarDishNode, "RadarBarH", cubeMesh, glm::vec3(0.0f), 0.0f,
                    glm::vec3(2.4f, 0.16f, 0.25f), bladeMat, true, false, true, 4);
        addMeshNode(radarDishNode, "RadarBarV", cubeMesh, glm::vec3(0.0f), 0.0f,
                    glm::vec3(0.25f, 2.4f, 0.16f), bladeMat, true, false, true, 4);

        Material beaconMat;
        beaconMat.colorTint = glm::vec3(1.0f, 0.35f, 0.08f);
        beaconMat.emissive = glm::vec3(1.2f, 0.45f, 0.10f);
        beaconBulbNode = addMeshNode(radarTurretNode, "TowerBeacon", sphereMesh, glm::vec3(0.0f, 1.45f, 0.0f),
                                     0.0f, glm::vec3(0.45f), beaconMat, false);
    }

    // 9. Assimp Model #3: Pine Trees around the circuit (E3, Selectable id=6 on hero tree)
    {
        const glm::vec3 treePositions[] = {
            {-44.0f, 0.0f, -24.0f}, {-46.0f, 0.0f, 8.0f}, {-40.0f, 0.0f, 26.0f},
            {44.0f, 0.0f, -22.0f},  {48.0f, 0.0f, 12.0f}, {40.0f, 0.0f, 28.0f},
            {-22.0f, 0.0f, 31.0f},  {22.0f, 0.0f, 32.0f}, {-26.0f, 0.0f, -32.0f},
            {26.0f, 0.0f, -31.0f},  {8.0f, 0.0f, 4.0f},   {-18.0f, 0.0f, -4.0f}
        };
        for (int i = 0; i < 12; ++i) {
            auto tree = std::make_unique<SceneNode>("PineTree");
            tree->model = &pineTreeModel;
            if (i == 0) {
                tree->selectable = true;
                tree->selectId = 6;
            }
            float sc = 0.85f + 0.15f * (i % 3);
            glm::mat4 M = glm::translate(glm::mat4(1.0f), treePositions[i]);
            M = glm::rotate(M, static_cast<float>(i) * 0.8f, glm::vec3(0.0f, 1.0f, 0.0f));
            M = glm::scale(M, glm::vec3(sc));
            tree->localTransform = M;
            root->addChild(std::move(tree));
        }
    }

    // 10. Semi-transparent Glass Objects (A3: >= 3 semi-transparent objects sorted by distance)
    {
        // Grandstand glass safety railing (3 glass panes)
        Material glassMat;
        glassMat.colorTint = glm::vec3(0.35f, 0.78f, 0.95f);
        glassMat.shininess = 128.0f;
        glassMat.alpha = 0.42f;
        for (int i = -1; i <= 1; ++i) {
            addMeshNode(root.get(), "GrandstandGlassPane", cubeMesh,
                        glm::vec3(static_cast<float>(i) * 4.2f, 1.1f, -26.4f),
                        0.0f, glm::vec3(3.8f, 1.3f, 0.10f), glassMat, false, true);
        }

        // 2 Semi-transparent holographic sector arches over the track
        Material sectorMat;
        sectorMat.colorTint = glm::vec3(0.15f, 0.92f, 0.75f);
        sectorMat.emissive = glm::vec3(0.08f, 0.35f, 0.28f);
        sectorMat.alpha = 0.32f;
        const float sectorAngles[2] = {PI_SCN * 0.5f, PI_SCN * 1.5f};
        for (float th : sectorAngles) {
            TrackFrame f = Track::frameAt(th);
            addMeshNode(root.get(), "SectorHoloBanner", cubeMesh,
                        f.pos + glm::vec3(0.0f, 2.8f, 0.0f), f.yaw,
                        glm::vec3(0.12f, 4.2f, Track::ROAD_W), sectorMat, false, true);
        }
    }

    // 11. Drivable Car with 3-Level Hierarchy (E6, Selectable id=1)
    car.buildHierarchy(root.get(), cubeMesh, cylMesh, texCarDiff, texCarSpec, 1);
}

void Scene::update(float dt, float rawDt, bool accel, bool brake, float steerIn,
                   bool camFwd, bool camBack, bool camLeft, bool camRight,
                   bool camUp, bool camDown, bool camBoost) {
    elapsedTime += dt;

    car.update(dt, accel, brake, steerIn, track);

    // Animate start gate barrier arm (E7)
    float targetGateAngle = gateOpen ? glm::radians(75.0f) : 0.0f;
    gateAngle += (targetGateAngle - gateAngle) * std::min(1.0f, rawDt * 7.0f);
    if (gateArmPivot) {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.25f, -5.2f));
        m = glm::rotate(m, -gateAngle, glm::vec3(1.0f, 0.0f, 0.0f));
        gateArmPivot->localTransform = m;
    }

    // Animate 3-level Marshal Tower Radar (E6)
    if (radarTurretNode) {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 6.45f, 0.0f));
        m = glm::rotate(m, elapsedTime * 0.85f, glm::vec3(0.0f, 1.0f, 0.0f));
        radarTurretNode->localTransform = m;
    }
    if (radarDishNode) {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.95f, 0.0f));
        m = glm::rotate(m, elapsedTime * 3.4f, glm::vec3(0.0f, 0.0f, 1.0f));
        radarDishNode->localTransform = m;
    }

    // Pulsing caution beacon + lamp visuals
    float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 5.0f);
    if (beaconBulbNode) {
        beaconBulbNode->materialOverride.emissive = lightsEnabled
            ? glm::vec3(1.4f, 0.5f, 0.1f) * (0.35f + 0.65f * pulse)
            : glm::vec3(0.05f);
    }
    for (SceneNode* bulb : lampBulbNodes) {
        if (bulb) {
            bulb->materialOverride.emissive = lightsEnabled
                ? glm::vec3(1.0f, 0.9f, 0.55f)
                : glm::vec3(0.05f);
        }
    }

    // Update Camera (E2: all movements use rawDt)
    camera.updateFollow(rawDt, car.pos, car.yaw);
    camera.updateFree(rawDt, camFwd, camBack, camLeft, camRight, camUp, camDown, camBoost);
    camera.updateOrbital(rawDt, camLeft, camRight, camUp, camDown);

    // Update entire scene graph world matrices
    root->updateHierarchy();
}

void Scene::getEnvironmentParams(glm::vec3& sunDir, glm::vec3& sunAmb, glm::vec3& sunDiff,
                                 glm::vec3& sunSpec, glm::vec3& skyTint, glm::vec3& fogCol) const {
    if (timeOfDay == TimeOfDay::Day) {
        sunDir  = glm::normalize(glm::vec3(-0.45f, -0.82f, -0.35f));
        sunAmb  = glm::vec3(0.32f, 0.34f, 0.38f);
        sunDiff = glm::vec3(0.95f, 0.93f, 0.88f);
        sunSpec = glm::vec3(0.85f, 0.85f, 0.80f);
        skyTint = glm::vec3(1.00f, 1.00f, 1.00f);
        fogCol  = glm::vec3(0.70f, 0.82f, 0.94f);
    } else if (timeOfDay == TimeOfDay::Sunset) {
        sunDir  = glm::normalize(glm::vec3(-0.75f, -0.32f, -0.55f));
        sunAmb  = glm::vec3(0.28f, 0.20f, 0.18f);
        sunDiff = glm::vec3(1.00f, 0.56f, 0.30f);
        sunSpec = glm::vec3(1.00f, 0.65f, 0.38f);
        skyTint = glm::vec3(1.00f, 0.62f, 0.45f);
        fogCol  = glm::vec3(0.76f, 0.48f, 0.38f);
    } else {
        sunDir  = glm::normalize(glm::vec3(0.30f, -0.75f, 0.50f));
        sunAmb  = glm::vec3(0.07f, 0.09f, 0.15f);
        sunDiff = glm::vec3(0.16f, 0.20f, 0.32f);
        sunSpec = glm::vec3(0.20f, 0.24f, 0.35f);
        skyTint = glm::vec3(0.14f, 0.18f, 0.32f);
        fogCol  = glm::vec3(0.06f, 0.08f, 0.14f);
    }
}

void Scene::collectDrawItems(const SceneNode* node, const glm::vec3& camPos,
                             std::vector<DrawItem>& opaque, std::vector<DrawItem>& transparent) const {
    if (!node) return;
    glm::vec3 worldPos(node->worldTransform[3]);
    float dist = glm::length(camPos - worldPos);

    if (node->mesh) {
        Material mat = node->useMaterialOverride ? node->materialOverride : node->mesh->material;
        DrawItem item{node, node->mesh, mat, node->worldTransform, dist};
        if (node->transparent || mat.alpha < 0.99f) transparent.push_back(item);
        else opaque.push_back(item);
    }
    if (node->model) {
        for (const Mesh& m : node->model->meshes) {
            DrawItem item{node, &m, m.material, node->worldTransform, dist};
            if (node->transparent || m.material.alpha < 0.99f) transparent.push_back(item);
            else opaque.push_back(item);
        }
    }
    for (const auto& child : node->children) {
        collectDrawItems(child.get(), camPos, opaque, transparent);
    }
}

void Scene::setupLightingUniforms(const glm::vec3& camPos, const glm::vec3& sunDir,
                                  const glm::vec3& sunDiff, const glm::vec3& sunAmb,
                                  const glm::vec3& sunSpec, const glm::vec3& fogCol) const {
    phongShader.setVec3("uViewPos", camPos);
    phongShader.setVec3("uDirLight.direction", sunDir);
    phongShader.setVec3("uDirLight.ambient", sunAmb);
    phongShader.setVec3("uDirLight.diffuse", sunDiff);
    phongShader.setVec3("uDirLight.specular", sunSpec);

    // Point lights: 6 trackside lamps + 1 pulsing beacon on marshal tower
    float lampBoost = (timeOfDay == TimeOfDay::Night) ? 1.5f : (timeOfDay == TimeOfDay::Sunset ? 1.1f : 0.45f);
    int nPoints = std::min(6, static_cast<int>(lampLightPositions.size()));
    phongShader.setInt("uNumPointLights", nPoints + 1);
    for (int i = 0; i < nPoints; ++i) {
        std::string p = "uPointLights[" + std::to_string(i) + "].";
        phongShader.setVec3(p + "position", lampLightPositions[i]);
        phongShader.setFloat(p + "constant", 1.0f);
        phongShader.setFloat(p + "linear", 0.045f);
        phongShader.setFloat(p + "quadratic", 0.0075f);
        phongShader.setVec3(p + "ambient", glm::vec3(0.05f, 0.045f, 0.025f) * lampBoost);
        phongShader.setVec3(p + "diffuse", glm::vec3(1.0f, 0.88f, 0.55f) * lampBoost);
        phongShader.setVec3(p + "specular", glm::vec3(0.9f, 0.8f, 0.5f) * lampBoost);
        phongShader.setInt(p + "enabled", lightsEnabled ? 1 : 0);
    }
    // Pulsing caution beacon point light
    {
        float pulse = 0.5f + 0.5f * std::sin(elapsedTime * 5.0f);
        std::string p = "uPointLights[" + std::to_string(nPoints) + "].";
        phongShader.setVec3(p + "position", glm::vec3(-8.0f, 8.0f, 0.0f));
        phongShader.setFloat(p + "constant", 1.0f);
        phongShader.setFloat(p + "linear", 0.07f);
        phongShader.setFloat(p + "quadratic", 0.017f);
        phongShader.setVec3(p + "ambient", glm::vec3(0.04f, 0.015f, 0.005f));
        phongShader.setVec3(p + "diffuse", glm::vec3(1.2f, 0.45f, 0.1f) * (0.4f + 0.9f * pulse));
        phongShader.setVec3(p + "specular", glm::vec3(1.0f, 0.45f, 0.1f) * (0.4f + 0.9f * pulse));
        phongShader.setInt(p + "enabled", lightsEnabled ? 1 : 0);
    }

    // 2 Car Headlight SpotLights (animated with car!)
    glm::vec3 fwd = car.forward3D();
    glm::vec3 left = car.left3D();
    glm::vec3 carBase(car.pos.x, 0.7f, car.pos.y);
    glm::vec3 spotDir = glm::normalize(fwd + glm::vec3(0.0f, -0.14f, 0.0f));
    phongShader.setInt("uNumSpotLights", 2);
    for (int i = 0; i < 2; ++i) {
        float side = (i == 0) ? -0.58f : 0.58f;
        std::string s = "uSpotLights[" + std::to_string(i) + "].";
        phongShader.setVec3(s + "position", carBase + fwd * 1.75f + left * side);
        phongShader.setVec3(s + "direction", spotDir);
        phongShader.setFloat(s + "cutOff", std::cos(glm::radians(15.0f)));
        phongShader.setFloat(s + "outerCutOff", std::cos(glm::radians(26.0f)));
        phongShader.setFloat(s + "constant", 1.0f);
        phongShader.setFloat(s + "linear", 0.035f);
        phongShader.setFloat(s + "quadratic", 0.005f);
        phongShader.setVec3(s + "ambient", glm::vec3(0.0f));
        phongShader.setVec3(s + "diffuse", glm::vec3(1.3f, 1.25f, 1.0f));
        phongShader.setVec3(s + "specular", glm::vec3(1.1f, 1.1f, 0.9f));
        phongShader.setInt(s + "enabled", (car.headlightsOn && lightsEnabled) ? 1 : 0);
    }

    phongShader.setInt("uEnableShadows", shadowsEnabled ? 1 : 0);
    phongShader.setInt("uEnableFog", fogEnabled ? 1 : 0);
    phongShader.setVec3("uFogColor", fogCol);
    phongShader.setFloat("uFogDensity", fogDensity);
}

void Scene::drawItemWithPhong(const DrawItem& item) const {
    phongShader.setMat4("uModel", item.model);
    glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(item.model)));
    phongShader.setMat3("uNormalMatrix", normalMat);

    phongShader.setVec3("uColorTint", item.mat.colorTint);
    phongShader.setVec3("uEmissive", item.mat.emissive);
    phongShader.setVec2("uTexScale", item.mat.texScale);
    phongShader.setFloat("uShininess", item.mat.shininess);
    phongShader.setFloat("uAlpha", item.mat.alpha);

    if (item.mat.diffuseMap != 0) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, item.mat.diffuseMap);
        phongShader.setInt("uDiffuseMap", 0);
        phongShader.setInt("uUseDiffuseMap", 1);
    } else {
        phongShader.setInt("uUseDiffuseMap", 0);
    }

    if (item.mat.specularMap != 0) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, item.mat.specularMap);
        phongShader.setInt("uSpecularMap", 1);
        phongShader.setInt("uUseSpecularMap", 1);
    } else {
        phongShader.setInt("uUseSpecularMap", 0);
    }

    item.mesh->draw();
}

void Scene::render(int winW, int winH, float fps, bool paused) {
    if (winW <= 0 || winH <= 0) return;

    glm::vec3 sunDir, sunAmb, sunDiff, sunSpec, skyTint, fogCol;
    getEnvironmentParams(sunDir, sunAmb, sunDiff, sunSpec, skyTint, fogCol);

    glm::vec3 camPos = camera.getPosition(car.pos);
    glm::mat4 view = camera.getViewMatrix(car.pos, car.yaw);
    glm::mat4 projection = glm::perspective(glm::radians(60.0f), static_cast<float>(winW) / winH, 0.1f, 400.0f);

    std::vector<DrawItem> opaqueItems, transparentItems;
    collectDrawItems(root.get(), camPos, opaqueItems, transparentItems);

    // 1. Directional Shadow Map Pass (A8)
    shadowMap.updateLightMatrix(sunDir);
    if (shadowsEnabled) {
        shadowMap.beginPass();
        for (const auto& item : opaqueItems) {
            if (!item.node->castsShadow) continue;
            shadowMap.shader.setMat4("uModel", item.model);
            item.mesh->draw();
        }
        shadowMap.endPass(winW, winH);
    }

    // 2. Render 3D Scene into Post-Processing FBO (A4)
    postProcessor.resize(winW, winH);
    postProcessor.beginScene();

    glClearColor(fogCol.r, fogCol.g, fogCol.b, 1.0f);
    glClearStencil(0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    // 2a. Phong opaque pass + stencil write for selected object (E5, A5)
    phongShader.use();
    phongShader.setMat4("uView", view);
    phongShader.setMat4("uProjection", projection);
    phongShader.setMat4("uLightSpaceMatrix", shadowMap.lightSpaceMatrix);
    setupLightingUniforms(camPos, sunDir, sunDiff, sunAmb, sunSpec, fogCol);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, shadowMap.depthTex);
    phongShader.setInt("uShadowMap", 2);

    for (const auto& item : opaqueItems) {
        bool isSelected = (selectedId > 0 && item.node->selectable && item.node->selectId == selectedId);
        if (isSelected) {
            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilMask(0xFF);
        } else {
            glStencilFunc(GL_ALWAYS, 0, 0xFF);
            glStencilMask(0x00);
        }
        drawItemWithPhong(item);
    }

    // 2b. Instanced Grass (A6: 1800 tufts in 1 draw call)
    glStencilMask(0x00);
    instancedGrass.draw(view, projection, camPos, elapsedTime, sunDir, sunDiff, sunAmb,
                        fogEnabled, fogCol, fogDensity);

    // 2c. Skybox drawn last among opaques with GL_LEQUAL (A1)
    skybox.draw(view, projection, skyTint, fogEnabled, fogCol);

    // 2d. Stencil Selection Outline Pass (A5)
    if (selectedId > 0) {
        glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
        glStencilMask(0x00);
        glDisable(GL_DEPTH_TEST);

        outlineShader.use();
        outlineShader.setMat4("uView", view);
        outlineShader.setMat4("uProjection", projection);
        outlineShader.setFloat("uOutlineWidth", 0.055f);
        outlineShader.setVec3("uOutlineColor", glm::vec3(1.0f, 0.85f, 0.15f));

        for (const auto& item : opaqueItems) {
            if (item.node->selectable && item.node->selectId == selectedId) {
                outlineShader.setMat4("uModel", item.model);
                outlineShader.setMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(item.model))));
                item.mesh->draw();
            }
        }
        glEnable(GL_DEPTH_TEST);
    }
    glStencilMask(0xFF);
    glDisable(GL_STENCIL_TEST);

    // 2e. Semi-transparent pass sorted back-to-front (A3)
    std::sort(transparentItems.begin(), transparentItems.end(),
              [](const DrawItem& a, const DrawItem& b) { return a.distToCam > b.distToCam; });

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    phongShader.use();
    for (const auto& item : transparentItems) {
        drawItemWithPhong(item);
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // 3. Draw Post-Processed Quad to Screen (A4)
    postProcessor.endAndDraw();

    // 4. 2D HUD Overlay
    hud.renderFrame(winW, winH, car, camera.modeName(), timeOfDayName(),
                    postProcessor.modeName(), selectedName(), fogEnabled,
                    shadowsEnabled, lightsEnabled, gateOpen, fps, paused);
}

void Scene::cycleTimeOfDay() {
    if (timeOfDay == TimeOfDay::Day) timeOfDay = TimeOfDay::Sunset;
    else if (timeOfDay == TimeOfDay::Sunset) timeOfDay = TimeOfDay::Night;
    else timeOfDay = TimeOfDay::Day;
}

void Scene::toggleLights() {
    lightsEnabled = !lightsEnabled;
    car.headlightsOn = lightsEnabled;
    car.syncSceneGraph();
}

void Scene::toggleGate() { gateOpen = !gateOpen; }
void Scene::toggleFog() { fogEnabled = !fogEnabled; }
void Scene::adjustFogDensity(float delta) { fogDensity = std::clamp(fogDensity + delta, 0.002f, 0.035f); }
void Scene::toggleShadows() { shadowsEnabled = !shadowsEnabled; }
void Scene::cyclePostProcess() { postProcessor.cycleMode(); }
void Scene::cycleSelection() { selectedId = (selectedId + 1) % 7; }

std::vector<SelectableTarget> Scene::getSelectableTargets() const {
    return {
        {1, "RACE CAR",      glm::vec3(car.pos.x, 0.8f, car.pos.y), 2.3f},
        {2, "START GATE",    glm::vec3(Track::A, 3.0f, 0.0f), 6.0f},
        {3, "GRANDSTAND",    glm::vec3(0.0f, 2.5f, -29.8f), 7.5f},
        {4, "MARSHAL TOWER", glm::vec3(-8.0f, 4.0f, 0.0f), 4.0f},
        {5, "WOODEN CRATE",  glm::vec3(Track::frameAt(2.2f).pos.x, 0.8f, Track::frameAt(2.2f).pos.z), 2.5f},
        {6, "PINE TREE",     glm::vec3(-44.0f, 3.0f, -24.0f), 3.2f},
    };
}

void Scene::tryPickAtScreenPos(double mouseX, double mouseY, int winW, int winH) {
    if (winW <= 0 || winH <= 0) return;
    glm::mat4 view = camera.getViewMatrix(car.pos, car.yaw);
    glm::mat4 proj = glm::perspective(glm::radians(60.0f), static_cast<float>(winW) / winH, 0.1f, 400.0f);
    glm::vec4 viewport(0.0f, 0.0f, static_cast<float>(winW), static_cast<float>(winH));

    float sx = static_cast<float>(mouseX);
    float sy = static_cast<float>(winH) - static_cast<float>(mouseY);
    glm::vec3 nearPt = glm::unProject(glm::vec3(sx, sy, 0.0f), view, proj, viewport);
    glm::vec3 farPt  = glm::unProject(glm::vec3(sx, sy, 1.0f), view, proj, viewport);
    glm::vec3 rayDir = glm::normalize(farPt - nearPt);

    float bestT = 1e9f;
    int bestId = 0;
    for (const auto& tgt : getSelectableTargets()) {
        glm::vec3 oc = nearPt - tgt.center;
        float b = glm::dot(oc, rayDir);
        float c = glm::dot(oc, oc) - tgt.radius * tgt.radius;
        float disc = b * b - c;
        if (disc >= 0.0f) {
            float t = -b - std::sqrt(disc);
            if (t > 0.0f && t < bestT) {
                bestT = t;
                bestId = tgt.id;
            }
        }
    }
    selectedId = bestId;
}

std::string Scene::timeOfDayName() const {
    if (timeOfDay == TimeOfDay::Day) return "DAY";
    if (timeOfDay == TimeOfDay::Sunset) return "SUNSET";
    return "NIGHT";
}

std::string Scene::selectedName() const {
    for (const auto& t : getSelectableTargets()) {
        if (t.id == selectedId) return t.name;
    }
    return "NONE";
}

void Scene::printControlsToConsole() {
    std::printf(
        "\n==================== MINI RACING SCENE - CONTROLS ====================\n"
        "  Driving (Follow / Orbital / Top):\n"
        "    W / Up          : Accelerate (Z on AZERTY)\n"
        "    S / Down        : Brake / Reverse\n"
        "    A / D or Left/R : Steer (Q / D on AZERTY)\n"
        "    R               : Reset race & car position\n"
        "  Camera:\n"
        "    C               : Cycle camera (Follow -> Free -> Orbital -> Top)\n"
        "    Free Cam        : WASD + Mouse look, Space/Ctrl up-down, Shift x3, Wheel speed\n"
        "    Orbital Cam     : Mouse / Arrows orbit, Wheel zoom\n"
        "  Scene Interactions & Advanced Techniques:\n"
        "    T               : Change time of day (Day -> Sunset -> Night)\n"
        "    L               : Toggle car headlights & trackside lamps\n"
        "    E               : Open / close start gate barrier arm\n"
        "    Tab / LeftClick : Select object (Stencil selection outline)\n"
        "    F / [ / ]       : Toggle fog / decrease or increase fog density\n"
        "    O               : Toggle directional shadow mapping\n"
        "    P               : Cycle post-processing (Normal -> Vignette -> Gray -> Edge)\n"
        "  General:\n"
        "    H               : Print this controls help in console\n"
        "    Esc / X (pause) : Pause / Exit\n"
        "======================================================================\n\n"
    );
    std::fflush(stdout);
}

void Scene::destroy() {
    cubeMesh.destroy();
    cylMesh.destroy();
    coneMesh.destroy();
    sphereMesh.destroy();
    grandstandModel.destroy();
    marshalTowerModel.destroy();
    pineTreeModel.destroy();
    skybox.destroy();
    shadowMap.destroy();
    postProcessor.destroy();
    instancedGrass.destroy();
    hud.destroy();
    phongShader.destroy();
    outlineShader.destroy();
}
