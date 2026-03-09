#pragma once
#include "core/Window.h"
#include "render/Renderer.h"
#include "render/Camera.h"
#include "render/StarField.h"
#include "render/GlobeRenderer.h"
#include "scene/Scene.h"
#include "ui/UIManager.h"
#include "terrain/ChunkedTerrain.h"
#include <memory>
#include <string>
#include <vector>

namespace Engine {

class GameEngine {
public:
    GameEngine(int width = 1280, int height = 720, const std::string& title = "Game Engine");
    ~GameEngine();

    void run();
    void stop() { m_running = false; }

    Window&   getWindow()   { return *m_window; }
    Renderer& getRenderer() { return *m_renderer; }
    Camera&   getCamera()   { return *m_camera; }
    Scene&    getScene()    { return m_scene; }

    float getDeltaTime() const { return m_deltaTime; }
    float getTime()      const { return m_time; }

private:
    struct SpawnBase {
        std::shared_ptr<SceneObject> object;
        Vec3 position;
        Vec3 color;
    };

    struct NPC {
        std::shared_ptr<SceneObject> object;
        float health = 50.0f;
        float attackCooldown = 0.0f;
    };

    enum class ViewMode {
        Globe,
        Terrain,
        Play      // F3 – first/third person play mode
    };

    std::unique_ptr<Window>         m_window;
    std::unique_ptr<Renderer>       m_renderer;
    std::unique_ptr<Camera>         m_camera;
    std::unique_ptr<StarField>      m_starField;
    std::unique_ptr<GlobeRenderer>  m_globeRenderer;
    std::unique_ptr<UIManager>      m_ui;
    Scene          m_scene;
    ChunkedTerrain m_chunkedTerrain;

    // Globe rotation (drag)
    float m_globeRotX    = 0.0f;
    float m_globeRotY    = 0.0f;
    bool  m_globeDragging  = false;
    bool  m_freeCamActive  = false;
    float m_lastMouseX   = 0.0f;
    float m_lastMouseY   = 0.0f;

    // Globe scale (for lighting/water forwarding)
    float m_globeRadius  = 8.0f;

    // Play mode state
    Vec3  m_playerPos    = Vec3(0, 0, 0);
    float m_playerYaw    = 0.0f;
    float m_playerPitch  = 0.0f;
    float m_playerVelY   = 0.0f;
    bool  m_playerOnGround = false;
    std::shared_ptr<SceneObject> m_playerCube;  // the player cube object

    bool  m_running;
    float m_deltaTime;
    float m_time;
    float m_lastFrameTime;

    ViewMode m_viewMode;

    float m_fpsTimer;
    int   m_frameCount;
    float m_currentFPS;

    // Day/night cycle and dynamic atmospheric values
    Vec3  m_dynamicLightDir = Vec3(0.4f, 0.85f, 0.35f);
    Vec3  m_dynamicFogColor = Vec3(0.52f, 0.60f, 0.72f);
    float m_dynamicFogDensity = 0.35f;

    // GPU diagnostics (populated in init)
    std::string m_gpuVendor;
    std::string m_gpuRenderer;
    std::string m_gpuVersion;
    int m_gpuTotalMemMB = 0;
    bool m_legacyGpuMode = false;

    // Play-mode gameplay systems
    bool m_worldPaused = false;
    bool m_playMenuOpen = false;
    float m_playerHealth = 100.0f;
    float m_playerEnergy = 100.0f;
    float m_playerStamina = 100.0f;
    float m_playerMaxHealth = 100.0f;
    float m_playerMaxEnergy = 100.0f;
    float m_playerMaxStamina = 100.0f;
    int m_playerLevel = 1;
    int m_playerXP = 0;
    int m_playerStatPoints = 5;
    int m_playerEnergyPoints = 0;

    bool m_spearActive = false;
    float m_spearTimer = 0.0f;
    std::shared_ptr<SceneObject> m_spearObject;

    std::vector<SpawnBase> m_spawnBases;
    std::vector<NPC> m_npcs;

    void init();
    void processInput();
    void update();
    void render();
    void toggleViewMode();
    void enterPlayMode();
    void exitPlayMode();
    void loadConfig(const std::string& path);
    void spawnRandomBases(int count);
    void spawnNpcWave();
    void clearNpcs();
    void updateNpcs(float dt);
    void updateSpear(float dt);
};

} // namespace Engine
