#include <GL/glew.h>    // MUST come before any other GL headers
#include "core/Engine.h"
#include "input/Input.h"
#include "math/Mat4.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <random>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Engine {

static std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

static bool containsI(const std::string& haystack, const std::string& needle) {
    return toLowerCopy(haystack).find(toLowerCopy(needle)) != std::string::npos;
}

static float randRange(float minV, float maxV) {
    static std::mt19937 rng(1337u);
    std::uniform_real_distribution<float> dist(minV, maxV);
    return dist(rng);
}

GameEngine::GameEngine(int width, int height, const std::string& title)
    : m_running(false)
    , m_deltaTime(0)
    , m_time(0)
    , m_lastFrameTime(0)
    , m_viewMode(ViewMode::Globe)
    , m_fpsTimer(0.0f)
    , m_frameCount(0)
    , m_currentFPS(0.0f)
{
    m_window        = std::make_unique<Window>(width, height, title);
    m_renderer      = std::make_unique<Renderer>();
    m_camera        = std::make_unique<Camera>(45.0f, m_window->getAspectRatio(), 0.1f, 2000.0f);
    m_starField     = std::make_unique<StarField>();
    m_globeRenderer = std::make_unique<GlobeRenderer>();
    m_ui            = std::make_unique<UIManager>();
}

GameEngine::~GameEngine() {}

void GameEngine::init() {
    Input::init(m_window->getHandle());
    m_renderer->init();

    // GPU diagnostics and legacy profile detection
    const char* gpuVendor   = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    const char* gpuRenderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const char* gpuVersion  = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    m_gpuVendor   = gpuVendor   ? gpuVendor   : "Unknown";
    m_gpuRenderer = gpuRenderer ? gpuRenderer : "Unknown";
    m_gpuVersion  = gpuVersion  ? gpuVersion  : "Unknown";

    GLint totalMemKB = 0;
    // NVIDIA: GL_GPU_MEM_INFO_TOTAL_AVAILABLE_MEM_NVX (0x9048)
    glGetIntegerv(0x9048, &totalMemKB);
    if (glGetError() != GL_NO_ERROR) totalMemKB = 0;
    m_gpuTotalMemMB = totalMemKB / 1024;

    const bool isGeForce = containsI(m_gpuRenderer, "geforce");
    const bool isLikely300Series =
        containsI(m_gpuRenderer, "gt 3") ||
        containsI(m_gpuRenderer, "gts 3") ||
        containsI(m_gpuRenderer, "gtx 3") ||
        containsI(m_gpuRenderer, "310") ||
        containsI(m_gpuRenderer, "320") ||
        containsI(m_gpuRenderer, "330") ||
        containsI(m_gpuRenderer, "340") ||
        containsI(m_gpuRenderer, "350") ||
        containsI(m_gpuRenderer, "360") ||
        containsI(m_gpuRenderer, "370") ||
        containsI(m_gpuRenderer, "380");
    const bool isGL33 = containsI(m_gpuVersion, "3.3");
    m_legacyGpuMode = isLikely300Series || (isGeForce && isGL33);

    unsigned int starCount = m_legacyGpuMode ? 1800u : 5000u;
    m_starField->init(starCount);
    m_ui->init(m_window->getHandle());

    loadConfig("engine.cfg");

    // Space: black background, no fog
    m_renderer->setClearColor(Vec3(0.0f, 0.0f, 0.0f));
    m_renderer->setFogDensity(0.0f);
    m_renderer->setFogColor(Vec3(0.0f, 0.0f, 0.0f));
    m_renderer->setWaterLevel(-1.0f);
    m_renderer->setSnowLevel(18.0f);
    m_renderer->setMaxTerrainHeight(20.0f);
    m_renderer->setLightDir(Vec3(0.4f, 0.85f, 0.35f));

    // Terrain
    TerrainSettings terrainSettings;
    terrainSettings.chunkSize      = 64.0f;
    terrainSettings.baseResolution = m_legacyGpuMode ? 24 : 32;
    terrainSettings.heightScale    = 20.0f;
    terrainSettings.renderDistance = m_legacyGpuMode ? 192.0f : 256.0f;
    terrainSettings.noiseOctaves   = m_legacyGpuMode ? 5 : 7;
    terrainSettings.maxChunkBuildsPerFrame = m_legacyGpuMode ? 2 : 4;
    terrainSettings.lodDistances[0] = terrainSettings.renderDistance * 0.22f;
    terrainSettings.lodDistances[1] = terrainSettings.renderDistance * 0.46f;
    terrainSettings.lodDistances[2] = terrainSettings.renderDistance * 0.72f;
    terrainSettings.lodDistances[3] = terrainSettings.renderDistance;
    m_chunkedTerrain.init(terrainSettings);

    // Globe renderer (procedural displaced planet sphere)
    m_globeRenderer->init(terrainSettings.seed, m_legacyGpuMode ? 64 : 128, m_legacyGpuMode ? 64 : 128);
    m_globeRenderer->heightScale = 0.20f;

    // Globe camera
    m_camera->setPosition(Vec3(0, 4, 14));
    m_camera->setTarget(Vec3(0, 0, 0));
    m_camera->moveSpeed = 12.0f;

    // Player cube (hidden until play mode)
    m_playerCube = m_scene.createPrimitive(PrimitiveType::Cube, "Player");
    m_playerCube->setColor(Vec3(0.25f, 0.55f, 1.0f));
    m_playerCube->setVisible(false);

    // Spear drone object (activated with E in play mode)
    m_spearObject = m_scene.createPrimitive(PrimitiveType::Cone, "SpearDrone");
    m_spearObject->setColor(Vec3(0.95f, 0.92f, 0.25f));
    m_spearObject->getTransform().setScale(0.6f);
    m_spearObject->setVisible(false);

    // Initial random NPC spawn bases
    spawnRandomBases(m_ui->npcSpawnBaseCount);

    std::cout << "=== Planet Engine Cardinal ===" << std::endl;
    std::cout << "GPU Vendor  : " << m_gpuVendor << std::endl;
    std::cout << "GPU Renderer: " << m_gpuRenderer << std::endl;
    std::cout << "GPU OpenGL  : " << m_gpuVersion << std::endl;
    if (m_gpuTotalMemMB > 0)
        std::cout << "GPU VRAM    : " << m_gpuTotalMemMB << " MB" << std::endl;
    std::cout << "Legacy GPU Mode: " << (m_legacyGpuMode ? "ON (optimized for older cards)" : "OFF") << std::endl;

    // Pass GPU info to UI
    m_ui->gpuVendor     = m_gpuVendor;
    m_ui->gpuRenderer   = m_gpuRenderer;
    m_ui->gpuVersion    = m_gpuVersion;
    m_ui->gpuTotalMemMB = m_gpuTotalMemMB;
    m_ui->legacyGpuMode = m_legacyGpuMode;
    m_ui->playerMaxHealth = m_playerMaxHealth;
    m_ui->playerMaxEnergy = m_playerMaxEnergy;
    m_ui->playerMaxStamina = m_playerMaxStamina;
    m_ui->playerHealth = m_playerHealth;
    m_ui->playerEnergy = m_playerEnergy;
    m_ui->playerStamina = m_playerStamina;
    m_ui->playerLevel = m_playerLevel;
    m_ui->playerXP = m_playerXP;
    m_ui->playerStatPoints = m_playerStatPoints;
    m_ui->playerEnergyPoints = m_playerEnergyPoints;
    if (m_legacyGpuMode) {
        m_ui->renderDistance = terrainSettings.renderDistance;
        m_ui->showMiniMap = false;
    }

    std::cout << "Tab   : Globe -> Terrain -> Globe" << std::endl;
    std::cout << "F3    : Enter / Exit Play Mode"    << std::endl;
    std::cout << "Globe : LMB drag to rotate"        << std::endl;
    std::cout << "Terrain: WASD + RMB look"          << std::endl;
    std::cout << "Play   : WASD move, Mouse look"    << std::endl;
    std::cout << "Esc   : Quit (or Exit play mode)"  << std::endl;
    std::cout << "==============================" << std::endl;
}

void GameEngine::run() {
    init();
    m_running = true;
    m_lastFrameTime = static_cast<float>(glfwGetTime());

    while (m_running && !m_window->shouldClose()) {
        float currentTime = static_cast<float>(glfwGetTime());
        m_deltaTime = currentTime - m_lastFrameTime;
        m_lastFrameTime = currentTime;
        m_time = currentTime;

        m_window->pollEvents();
        Input::update();

        processInput();
        update();
        render();

        // Sync VSync state from UI toggle
        glfwSwapInterval(m_ui->vsyncEnabled ? 1 : 0);

        m_window->swapBuffers();
    }

    m_ui->shutdown();
}

void GameEngine::processInput() {
    bool uiWantsMouse = m_ui->wantsMouse();
    bool uiWantsKB    = m_ui->wantsKeyboard();

    // Engine-level mode keys should still work even when the UI has focus.
    // This keeps Tab/F3 usable while tweaking settings in the side panel.

    // ── Escape: exit play mode OR quit ───────────────────────────
    if (Input::isKeyJustPressed(GLFW_KEY_ESCAPE)) {
        if (m_viewMode == ViewMode::Play) {
            exitPlayMode();
        } else if (!uiWantsKB) {
            m_running = false;
        }
    }

    // ── Tab: toggle Globe <-> Terrain; in play mode it exits back to Terrain ──
    if (Input::isKeyJustPressed(GLFW_KEY_TAB)) {
        if (m_viewMode == ViewMode::Play) {
            exitPlayMode();
        } else {
            toggleViewMode();
        }
    }

    // ── F3: toggle play mode ─────────────────────────────────────
    if (Input::isKeyJustPressed(GLFW_KEY_F3)) {
        if (m_viewMode == ViewMode::Play)
            exitPlayMode();
        else
            enterPlayMode();
    }

    // ════════════════════════════════════════════════════════════
    //  PLAY MODE input
    // ════════════════════════════════════════════════════════════
    if (m_viewMode == ViewMode::Play) {
        if (Input::isKeyJustPressed(GLFW_KEY_M)) {
            m_playMenuOpen = !m_playMenuOpen;
            m_worldPaused = m_playMenuOpen;
        }

        if (Input::isKeyJustPressed(GLFW_KEY_E)) {
            if (m_spearActive) {
                m_spearActive = false;
            } else if (m_playerEnergy > 5.0f) {
                m_spearActive = true;
            }
        }

        if (m_worldPaused) {
            if (m_freeCamActive) {
                m_freeCamActive = false;
                m_window->setCursorMode(false);
            }
            return;
        }

        // Mouse always captured in play mode
        if (!m_freeCamActive) {
            m_freeCamActive = true;
            m_window->setCursorMode(true);
        }
        Vec3 delta = Input::getMouseDelta();
        m_playerYaw   -= delta.x * m_camera->mouseSensitivity;
        m_playerPitch -= delta.y * m_camera->mouseSensitivity;
        if (m_playerPitch >  80.0f) m_playerPitch =  80.0f;
        if (m_playerPitch < -80.0f) m_playerPitch = -80.0f;

        // WASD moves the player cube relative to camera-facing direction.
        float walkSpeed = std::max(0.1f, m_ui->playWalkSpeed);
        if (Input::isKeyPressed(GLFW_KEY_LEFT_SHIFT)) walkSpeed *= std::max(1.0f, m_ui->playSprintMultiplier);
        Vec3 camForward = m_camera->getForward();
        camForward.y = 0.0f;
        if (camForward.length() < 0.001f) camForward = Vec3(0.0f, 0.0f, -1.0f);
        camForward = camForward.normalized();
        Vec3 right = Vec3(camForward.z, 0.0f, -camForward.x).normalized();

        if (Input::isKeyPressed(GLFW_KEY_W)) m_playerPos = m_playerPos + camForward * walkSpeed * m_deltaTime;
        if (Input::isKeyPressed(GLFW_KEY_S)) m_playerPos = m_playerPos - camForward * walkSpeed * m_deltaTime;
        if (Input::isKeyPressed(GLFW_KEY_A)) m_playerPos = m_playerPos - right      * walkSpeed * m_deltaTime;
        if (Input::isKeyPressed(GLFW_KEY_D)) m_playerPos = m_playerPos + right      * walkSpeed * m_deltaTime;

        // Jump (space) when grounded
        if (m_playerOnGround && Input::isKeyJustPressed(GLFW_KEY_SPACE)) {
            m_playerVelY = std::max(0.1f, m_ui->playJumpVelocity);
            m_playerOnGround = false;
        }
        return;  // skip all other input handling
    }

    Vec3 mousePos = Input::getMousePosition();
    float mx = mousePos.x;
    float my = mousePos.y;

    // ── Globe mode: LMB drag rotates the globe ───────────────────
    if (m_viewMode == ViewMode::Globe && !uiWantsMouse) {
        bool lmbDown = Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
        if (lmbDown) {
            if (!m_globeDragging) {
                m_globeDragging = true;
                m_lastMouseX = mx;
                m_lastMouseY = my;
            } else {
                float dx = mx - m_lastMouseX;
                float dy = my - m_lastMouseY;
                const float sensitivity = 0.005f;
                m_globeRotY += dx * sensitivity;
                m_globeRotX += dy * sensitivity;
                const float lim = 1.55f;
                if (m_globeRotX >  lim) m_globeRotX =  lim;
                if (m_globeRotX < -lim) m_globeRotX = -lim;
                m_lastMouseX = mx;
                m_lastMouseY = my;
            }
        } else {
            m_globeDragging = false;
        }
    }

    // ── RMB: free-look camera ────────────────────────────────────
    bool rmbDown = !uiWantsMouse && Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);
    if (rmbDown) {
        if (!m_freeCamActive) {
            m_freeCamActive = true;
            m_window->setCursorMode(true);
        }
        Vec3 delta = Input::getMouseDelta();
        m_camera->processMouseMovement(delta.x, delta.y);
    } else {
        if (m_freeCamActive) {
            m_freeCamActive = false;
            m_window->setCursorMode(false);
        }
    }

    // ── Scroll zoom ──────────────────────────────────────────────
    if (!uiWantsMouse) {
        float scroll = Input::getScrollDelta();
        if (scroll != 0.0f) {
            Vec3 forward = m_camera->getForward();
            m_camera->setPosition(m_camera->getPosition() + forward * scroll * 2.0f);
        }
    }

    // ── WASD free cam ────────────────────────────────────────────
    if (!uiWantsKB) {
        float speed = m_camera->moveSpeed;
        if (Input::isKeyPressed(GLFW_KEY_LEFT_SHIFT) || Input::isKeyPressed(GLFW_KEY_RIGHT_SHIFT))
            speed *= 3.0f;
        Vec3 pos = m_camera->getPosition();
        Vec3 fw  = m_camera->getForward();
        Vec3 rt  = m_camera->getRight();
        Vec3 up  = Vec3(0, 1, 0);
        if (Input::isKeyPressed(GLFW_KEY_W)) pos = pos + fw * speed * m_deltaTime;
        if (Input::isKeyPressed(GLFW_KEY_S)) pos = pos - fw * speed * m_deltaTime;
        if (Input::isKeyPressed(GLFW_KEY_A)) pos = pos - rt * speed * m_deltaTime;
        if (Input::isKeyPressed(GLFW_KEY_D)) pos = pos + rt * speed * m_deltaTime;
        if (Input::isKeyPressed(GLFW_KEY_Q)) pos = pos - up * speed * m_deltaTime;
        if (Input::isKeyPressed(GLFW_KEY_E)) pos = pos + up * speed * m_deltaTime;
        m_camera->setPosition(pos);
    }
}

void GameEngine::update() {
    m_camera->setAspectRatio(m_window->getAspectRatio());
    // NOTE: Camera::update(processKeyboard) is NOT called here.
    // Engine::processInput() handles all WASD/movement to avoid double-processing.

    // Sync editable gameplay settings from UI.
    m_playerMaxHealth = std::max(50.0f, m_ui->playerMaxHealth);
    m_playerMaxEnergy = std::max(50.0f, m_ui->playerMaxEnergy);
    m_playerMaxStamina = std::max(50.0f, m_ui->playerMaxStamina);
    m_worldPaused = m_ui->worldPaused || m_playMenuOpen;

    if (m_ui->requestAddEnergyPoint) {
        if (m_playerStatPoints > 0) {
            m_playerStatPoints--;
            m_playerEnergyPoints++;
        }
        m_ui->requestAddEnergyPoint = false;
    }

    if (m_ui->requestRespawnNpcBases) {
        spawnRandomBases(m_ui->npcSpawnBaseCount);
        m_ui->requestRespawnNpcBases = false;
    }
    if (m_ui->requestClearNpcs) {
        clearNpcs();
        m_ui->requestClearNpcs = false;
    }
    if (m_ui->requestSpawnNpcs) {
        spawnNpcWave();
        m_ui->requestSpawnNpcs = false;
    }

    // Day/night cycle and dynamic atmospheric settings.
    const float dayLengthSec = std::max(30.0f, m_ui->dayLengthSeconds);
    float phase = std::fmod(m_time, dayLengthSec) / dayLengthSec; // 0..1
    float sunAngle = phase * 2.0f * static_cast<float>(M_PI);
    m_dynamicLightDir = Vec3(std::cos(sunAngle), std::sin(sunAngle), 0.25f).normalized();

    float dayFactor = std::clamp((m_dynamicLightDir.y + 0.15f) / 1.15f, 0.0f, 1.0f);
    Vec3 nightFog(0.06f, 0.08f, 0.13f);
    Vec3 dayFog(0.52f, 0.60f, 0.72f);
    m_dynamicFogColor = nightFog + (dayFog - nightFog) * dayFactor;

    float rd = std::clamp(m_ui->renderDistance, 96.0f, 1400.0f);
    float rdNorm = (rd - 96.0f) / (1400.0f - 96.0f);
    float fogByDistance = 0.55f - rdNorm * 0.42f;
    float fogByTime = 0.22f + (1.0f - dayFactor) * 0.20f;
    m_dynamicFogDensity = std::clamp(fogByDistance + fogByTime, 0.05f, 0.75f);

    m_renderer->setLightDir(m_dynamicLightDir);

    // FPS counter
    m_frameCount++;
    m_fpsTimer += m_deltaTime;
    if (m_fpsTimer >= 0.5f) {
        m_currentFPS = static_cast<float>(m_frameCount) / m_fpsTimer;
        m_frameCount = 0;
        m_fpsTimer   = 0.0f;

        const char* modeStr =
            m_viewMode == ViewMode::Globe   ? "Globe" :
            m_viewMode == ViewMode::Terrain ? "Terrain" : "PLAY";
        std::ostringstream title;
        title << "Planet Engine Cardinal  |  FPS: " << static_cast<int>(m_currentFPS)
              << "  |  " << modeStr;
        m_window->setTitle(title.str());
    }

    // ── Play mode: keep player cube on terrain surface ──────────
    if (m_viewMode == ViewMode::Play) {
        // Passive regen for energy/stamina while not paused
        if (!m_worldPaused) {
            m_playerEnergy = std::min(m_playerMaxEnergy, m_playerEnergy + 10.0f * m_deltaTime);
            m_playerStamina = std::min(m_playerMaxStamina, m_playerStamina + 16.0f * m_deltaTime);
        }

        float groundH = m_chunkedTerrain.sampleHeight(m_playerPos.x, m_playerPos.z);

        // Basic character physics
        const float playerHalfHeight = 1.0f;
        const float gravity = std::max(0.1f, m_ui->playGravity);
        m_playerVelY -= gravity * m_deltaTime;
        m_playerPos.y += m_playerVelY * m_deltaTime;

        float groundY = groundH + playerHalfHeight;
        if (m_playerPos.y <= groundY) {
            m_playerPos.y = groundY;
            m_playerVelY = 0.0f;
            m_playerOnGround = true;
        } else {
            m_playerOnGround = false;
        }

        if (m_playerCube) {
            m_playerCube->getTransform().setPosition(m_playerPos);
            m_playerCube->getTransform().setRotation(Vec3(0.0f, m_playerYaw, 0.0f));
            m_playerCube->setVisible(true);
        }

        if (!m_worldPaused) {
            updateNpcs(m_deltaTime);
            updateSpear(m_deltaTime);
        }

        // Third-person camera: behind and above player
        float pitchRad = m_playerPitch * (float)(M_PI / 180.0);
        float yawRad   = m_playerYaw   * (float)(M_PI / 180.0);
        Vec3 camOffset(
            std::sin(yawRad)   * std::cos(pitchRad) * (-7.0f),
            std::sin(pitchRad) * 7.0f + 3.0f,
            std::cos(yawRad)   * std::cos(pitchRad) * (-7.0f)
        );
        Vec3 camPos = m_playerPos + camOffset;
        m_camera->setPosition(camPos);
        m_camera->setTarget(m_playerPos + Vec3(0, 1.0f, 0));

        auto& ts = m_chunkedTerrain.getSettings();
        ts.renderDistance = std::clamp(m_ui->renderDistance, 96.0f, 1400.0f);
        ts.lodDistances[0] = ts.renderDistance * 0.22f;
        ts.lodDistances[1] = ts.renderDistance * 0.46f;
        ts.lodDistances[2] = ts.renderDistance * 0.72f;
        ts.lodDistances[3] = ts.renderDistance;
        m_renderer->setFogColor(m_dynamicFogColor);
        m_renderer->setFogDensity(m_dynamicFogDensity);

        // Keep terrain streaming around player
        m_chunkedTerrain.update(m_playerPos);

        // Push runtime values to the UI (HUD + menu + tabs).
        m_ui->playModeActive = true;
        m_ui->playMenuOpen = m_playMenuOpen;
        m_ui->worldPaused = m_worldPaused;
        m_ui->playerHealth = m_playerHealth;
        m_ui->playerEnergy = m_playerEnergy;
        m_ui->playerStamina = m_playerStamina;
        m_ui->playerMaxHealth = m_playerMaxHealth;
        m_ui->playerMaxEnergy = m_playerMaxEnergy;
        m_ui->playerMaxStamina = m_playerMaxStamina;
        m_ui->playerLevel = m_playerLevel;
        m_ui->playerXP = m_playerXP;
        m_ui->playerStatPoints = m_playerStatPoints;
        m_ui->playerEnergyPoints = m_playerEnergyPoints;
        m_ui->spearActive = m_spearActive;
        m_ui->activeNpcCount = static_cast<int>(m_npcs.size());

        // Pull toggles that the pause menu can directly edit.
        m_playMenuOpen = m_ui->playMenuOpen;
        m_worldPaused = m_ui->worldPaused;
        return;
    }

    m_ui->playModeActive = false;
    m_ui->playMenuOpen = false;
    m_ui->worldPaused = false;

    // ── Terrain/Play: sync render distance, stream chunks ────────
    if (m_viewMode == ViewMode::Terrain || m_viewMode == ViewMode::Play) {
        auto& ts = m_chunkedTerrain.getSettings();
        ts.renderDistance = std::clamp(m_ui->renderDistance, 96.0f, 1400.0f);
        ts.lodDistances[0] = ts.renderDistance * 0.22f;
        ts.lodDistances[1] = ts.renderDistance * 0.46f;
        ts.lodDistances[2] = ts.renderDistance * 0.72f;
        ts.lodDistances[3] = ts.renderDistance;

        m_renderer->setFogColor(m_dynamicFogColor);
        m_renderer->setFogDensity(m_dynamicFogDensity);
        m_chunkedTerrain.update(m_camera->getPosition());
    }

    // Terrain regen from UI
    if (m_ui->needsTerrainRegen()) {
        m_chunkedTerrain.regenerate();
        // Sync seed to globe renderer so they match
        m_globeRenderer->setSeed(m_chunkedTerrain.getSettings().seed);
        m_renderer->setMaxTerrainHeight(m_chunkedTerrain.getSettings().heightScale);
        m_ui->clearTerrainRegen();
    }
}

void GameEngine::render() {
    m_renderer->beginFrame(*m_camera);
    m_ui->beginFrame();

    // Stars: always behind everything
    m_starField->render(*m_camera);

    if (m_viewMode == ViewMode::Globe) {
        // Procedural planet globe
        Mat4 globeModel = Mat4::rotateY(m_globeRotY)
                        * Mat4::rotateX(m_globeRotX)
                        * Mat4::scale(Vec3(m_globeRadius, m_globeRadius, m_globeRadius));
        m_globeRenderer->render(
            *m_camera, globeModel,
            m_dynamicLightDir,
            0.38f,   // waterLevel (0..1 fraction of height)
            0.82f    // snowLevel
        );

    } else if (m_viewMode == ViewMode::Terrain) {
        // Terrain fly-through view (frustum-culled)
        if (m_ui->showGrid)      m_renderer->drawGrid();
        if (m_ui->showWireframe) m_renderer->setWireframeMode(true);
        m_chunkedTerrain.render(*m_renderer, *m_camera, m_time);
        if (m_ui->showWireframe) m_renderer->setWireframeMode(false);

    } else {
        // Play mode: render terrain + player cube (frustum-culled)
        if (m_ui->showWireframe) m_renderer->setWireframeMode(true);
        m_chunkedTerrain.render(*m_renderer, *m_camera, m_time);
        if (m_ui->showWireframe) m_renderer->setWireframeMode(false);
        m_scene.render(*m_renderer, m_time);  // draws player cube
    }

    m_ui->render(*m_renderer, *m_camera, m_chunkedTerrain, m_currentFPS, m_time);
    m_ui->endFrame();
    m_renderer->endFrame();
}

void GameEngine::toggleViewMode() {
    m_globeDragging = false;

    if (m_viewMode == ViewMode::Globe) {
        m_viewMode = ViewMode::Terrain;
        if (m_freeCamActive) {
            m_freeCamActive = false;
            m_window->setCursorMode(false);
        }
        m_camera->setPosition(Vec3(0.0f, 30.0f, 60.0f));
        m_camera->setTarget(Vec3(0.0f, 10.0f, 0.0f));
        m_camera->moveSpeed = 40.0f;
        m_renderer->setFogDensity(0.4f);
        m_renderer->setFogColor(Vec3(0.52f, 0.60f, 0.72f));
        std::cout << "View: Terrain  (Tab to return to Globe, F3 for Play)" << std::endl;
    } else if (m_viewMode == ViewMode::Terrain) {
        m_viewMode = ViewMode::Globe;
        if (m_freeCamActive) {
            m_freeCamActive = false;
            m_window->setCursorMode(false);
        }
        m_camera->setPosition(Vec3(0.0f, 4.0f, 14.0f));
        m_camera->setTarget(Vec3(0.0f, 0.0f, 0.0f));
        m_camera->moveSpeed = 12.0f;
        m_renderer->setFogDensity(0.0f);
        std::cout << "View: Globe  (Tab for Terrain, F3 for Play)" << std::endl;
    }
}

void GameEngine::enterPlayMode() {
    m_globeDragging = false;
    m_playMenuOpen = false;
    m_worldPaused = false;

    // Start player at camera's position projected onto terrain
    Vec3 camPos = m_camera->getPosition();
    m_playerPos = Vec3(camPos.x, 0.0f, camPos.z);
    float groundH = m_chunkedTerrain.sampleHeight(m_playerPos.x, m_playerPos.z);
    m_playerPos.y = groundH + 1.0f;
    m_playerYaw   = m_camera->getYaw();
    m_playerPitch = 15.0f;
    m_playerVelY  = 0.0f;
    m_playerOnGround = true;

    m_viewMode = ViewMode::Play;
    if (m_playerCube) m_playerCube->setVisible(true);
    if (m_spearObject) m_spearObject->setVisible(false);
    m_spearActive = false;

    // Terrain rendering
    m_renderer->setFogDensity(0.4f);
    m_renderer->setFogColor(Vec3(0.52f, 0.60f, 0.72f));
    m_chunkedTerrain.update(m_playerPos);

    std::cout << "PLAY MODE – WASD to move, Mouse to look, Esc or F3 to exit" << std::endl;
}

void GameEngine::exitPlayMode() {
    m_viewMode = ViewMode::Terrain;
    if (m_playerCube) m_playerCube->setVisible(false);
    if (m_spearObject) m_spearObject->setVisible(false);
    m_spearActive = false;
    m_playMenuOpen = false;
    m_worldPaused = false;
    m_globeDragging = false;
    if (m_freeCamActive) {
        m_freeCamActive = false;
        m_window->setCursorMode(false);
    }
    // Return camera to overview of player's last position
    m_camera->setPosition(m_playerPos + Vec3(0.0f, 30.0f, 60.0f));
    m_camera->setTarget(m_playerPos);
    m_camera->moveSpeed = 40.0f;
    std::cout << "Exited play mode -> Terrain View" << std::endl;
}

void GameEngine::spawnRandomBases(int count) {
    // Remove old bases from scene.
    for (auto& b : m_spawnBases) {
        if (b.object) m_scene.removeObject(b.object.get());
    }
    m_spawnBases.clear();

    count = std::max(1, count);
    for (int i = 0; i < count; ++i) {
        float x = randRange(-600.0f, 600.0f);
        float z = randRange(-600.0f, 600.0f);
        float y = m_chunkedTerrain.sampleHeight(x, z) + 3.5f;
        Vec3 color(randRange(0.2f, 1.0f), randRange(0.2f, 1.0f), randRange(0.2f, 1.0f));

        auto base = m_scene.createPrimitive(PrimitiveType::Cube, "NPCSpawnBase");
        base->setColor(color);
        base->getTransform().setScale(Vec3(7.0f, 7.0f, 7.0f));
        base->getTransform().setPosition(Vec3(x, y, z));
        base->setVisible(true);

        m_spawnBases.push_back({base, Vec3(x, y, z), color});
    }
}

void GameEngine::clearNpcs() {
    for (auto& n : m_npcs) {
        if (n.object) m_scene.removeObject(n.object.get());
    }
    m_npcs.clear();
}

void GameEngine::spawnNpcWave() {
    if (m_spawnBases.empty()) spawnRandomBases(std::max(1, m_ui->npcSpawnBaseCount));

    int perBase = std::max(1, m_ui->npcPerBase);
    for (auto& b : m_spawnBases) {
        for (int i = 0; i < perBase; ++i) {
            float ox = randRange(-12.0f, 12.0f);
            float oz = randRange(-12.0f, 12.0f);
            float px = b.position.x + ox;
            float pz = b.position.z + oz;
            float py = m_chunkedTerrain.sampleHeight(px, pz) + 1.2f;

            auto npcObj = m_scene.createPrimitive(PrimitiveType::Cube, "NPC");
            npcObj->setColor(Vec3(0.95f, 0.25f, 0.25f));
            npcObj->getTransform().setScale(Vec3(1.2f, 2.0f, 1.2f));
            npcObj->getTransform().setPosition(Vec3(px, py, pz));
            npcObj->setVisible(true);

            NPC npc;
            npc.object = npcObj;
            npc.health = 50.0f;
            npc.attackCooldown = randRange(0.0f, 0.6f);
            m_npcs.push_back(npc);
        }
    }
}

void GameEngine::updateNpcs(float dt) {
    if (m_npcs.empty()) return;

    const float aggroRange = std::max(2.0f, m_ui->npcAggroRange);
    const float attackRange = std::max(0.5f, m_ui->npcAttackRange);
    const float speed = std::max(0.1f, m_ui->npcMoveSpeed);
    const float damage = std::max(0.1f, m_ui->npcDamage);

    for (size_t i = 0; i < m_npcs.size();) {
        NPC& npc = m_npcs[i];
        if (!npc.object) {
            m_npcs.erase(m_npcs.begin() + static_cast<long long>(i));
            continue;
        }

        npc.attackCooldown = std::max(0.0f, npc.attackCooldown - dt);

        Vec3 npos = npc.object->getTransform().getPosition();
        Vec3 toPlayer = m_playerPos - npos;
        float dist = toPlayer.length();

        if (m_ui->npcAggressive && dist < aggroRange) {
            Vec3 dir = dist > 0.001f ? toPlayer / dist : Vec3(0.0f, 0.0f, 0.0f);
            if (dist > attackRange) {
                npos = npos + Vec3(dir.x, 0.0f, dir.z) * speed * dt;
                npos.y = m_chunkedTerrain.sampleHeight(npos.x, npos.z) + 1.2f;
                npc.object->getTransform().setPosition(npos);
            } else if (npc.attackCooldown <= 0.0f) {
                m_playerHealth = std::max(0.0f, m_playerHealth - damage);
                npc.attackCooldown = 1.0f;
            }
        }
        ++i;
    }
}

void GameEngine::updateSpear(float dt) {
    if (!m_spearObject) return;

    if (!m_spearActive) {
        m_spearObject->setVisible(false);
        return;
    }

    const float drain = std::max(0.1f, m_ui->spearEnergyDrainPerSec);
    m_playerEnergy -= drain * dt;
    if (m_playerEnergy <= 0.0f) {
        m_playerEnergy = 0.0f;
        m_spearActive = false;
        m_spearObject->setVisible(false);
        return;
    }

    m_spearTimer += dt;
    float orbitA = m_time * 3.2f;
    Vec3 spearPos(
        m_playerPos.x + std::cos(orbitA) * 2.2f,
        m_playerPos.y + 2.0f + std::sin(m_time * 4.0f) * 0.25f,
        m_playerPos.z + std::sin(orbitA) * 2.2f
    );
    m_spearObject->setVisible(true);
    m_spearObject->getTransform().setPosition(spearPos);
    m_spearObject->getTransform().setRotation(Vec3(90.0f, m_time * 180.0f, 0.0f));

    float range = std::max(1.0f, m_ui->spearBaseRange + m_playerEnergyPoints * m_ui->spearRangePerEnergyPoint);
    float damage = std::max(0.1f, m_ui->spearDamage);

    if (m_spearTimer >= 0.33f) {
        m_spearTimer = 0.0f;
        for (size_t i = 0; i < m_npcs.size(); ++i) {
            if (!m_npcs[i].object) continue;
            Vec3 npos = m_npcs[i].object->getTransform().getPosition();
            if ((npos - m_playerPos).length() <= range) {
                m_npcs[i].health -= damage;
                if (m_npcs[i].health <= 0.0f) {
                    m_scene.removeObject(m_npcs[i].object.get());
                    m_npcs.erase(m_npcs.begin() + static_cast<long long>(i));
                    m_playerXP += 5;
                    break;
                }
                break;
            }
        }
    }
}

void GameEngine::loadConfig(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        // Write default config
        std::ofstream out(path);
        if (out.is_open()) {
            out << "# MEPENGINE Configuration\n";
            out << "terrainResolution=80\n";
            out << "terrainSize=200\n";
            out << "terrainHeight=15\n";
            out << "fogDensity=0.8\n";
            out << "waterLevel=-1\n";
            out << "snowLevel=18\n";
            out << "moveSpeed=12\n";
            out << "mouseSensitivity=0.1\n";
        }
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        try {
            if (key == "fogDensity") m_renderer->setFogDensity(std::stof(val));
            else if (key == "waterLevel") m_renderer->setWaterLevel(std::stof(val));
            else if (key == "snowLevel") m_renderer->setSnowLevel(std::stof(val));
            else if (key == "moveSpeed") m_camera->moveSpeed = std::stof(val);
            else if (key == "mouseSensitivity") m_camera->mouseSensitivity = std::stof(val);
        } catch (...) {}
    }
    std::cout << "Config loaded from: " << path << std::endl;
}

} // namespace Engine
