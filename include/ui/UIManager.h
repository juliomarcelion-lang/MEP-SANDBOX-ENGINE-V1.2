#pragma once
#include "terrain/ChunkedTerrain.h"
#include "render/Renderer.h"
#include "render/Camera.h"
#include <string>

struct GLFWwindow;

namespace Engine {

class UIManager {
public:
    UIManager();
    ~UIManager();

    void init(GLFWwindow* window);
    void shutdown();

    void beginFrame();
    void endFrame();

    // Called every frame - renders the "Planet Engine Cardinal" panel
    void render(Renderer& renderer, Camera& camera,
                ChunkedTerrain& terrain, float fps, float time);

    bool wantsMouse() const;
    bool wantsKeyboard() const;

    // Terrain regen flag (set by world settings tab)
    bool needsTerrainRegen() const { return m_regenTerrain; }
    void clearTerrainRegen() { m_regenTerrain = false; }

    // Quick settings exposed for Engine to read each frame
    bool showGrid      = true;
    bool showWireframe = false;
    float renderDistance = 256.0f;  // synced from slider
    bool showMiniMap   = true;

    // Environment tuning
    float dayLengthSeconds = 180.0f;

    // Play mode tuning
    float playWalkSpeed = 15.0f;
    float playSprintMultiplier = 2.5f;
    float playJumpVelocity = 9.0f;
    float playGravity = 24.0f;

    // GPU info (set once by Engine on startup)
    std::string gpuVendor;
    std::string gpuRenderer;
    std::string gpuVersion;
    int gpuTotalMemMB = 0;
    bool legacyGpuMode = false;

    // VSync toggle (engine reads this each frame)
    bool vsyncEnabled = false;

    // Play mode UI/gameplay bridge
    bool playModeActive = false;
    bool playMenuOpen = false;
    bool worldPaused = false;

    // Player runtime stats
    float playerHealth = 100.0f;
    float playerMaxHealth = 100.0f;
    float playerEnergy = 100.0f;
    float playerMaxEnergy = 100.0f;
    float playerStamina = 100.0f;
    float playerMaxStamina = 100.0f;
    int playerLevel = 1;
    int playerXP = 0;
    int playerStatPoints = 5;
    int playerEnergyPoints = 0;

    // Spear skill tuning
    bool spearActive = false;
    float spearBaseRange = 10.0f;
    float spearRangePerEnergyPoint = 2.0f;
    float spearEnergyDrainPerSec = 8.0f;
    float spearDamage = 16.0f;

    // NPC / spawner tuning
    bool npcAggressive = true;
    int npcSpawnBaseCount = 5;
    int npcPerBase = 2;
    float npcAggroRange = 28.0f;
    float npcAttackRange = 2.2f;
    float npcDamage = 8.0f;
    float npcMoveSpeed = 6.0f;
    int activeNpcCount = 0;

    // UI actions consumed by the engine
    bool requestAddEnergyPoint = false;
    bool requestRespawnNpcBases = false;
    bool requestSpawnNpcs = false;
    bool requestClearNpcs = false;

private:
    bool m_initialized = false;
    bool m_regenTerrain = false;
    float m_panelWidth = 290.0f;

    // World Settings state
    float m_lightAngleH  = 0.4f;
    float m_lightAngleV  = 0.85f;
    float m_fogDensity   = 0.0f;   // space = no fog by default
    float m_waterLevel   = -1.0f;
    float m_snowLevel    = 18.0f;

    // Noise preview texture
    unsigned int m_noiseTexture    = 0;
    int          m_noisePreviewSz  = 128;
    bool         m_noiseTexDirty   = true;

    // Live minimap texture (camera/player centered)
    unsigned int m_miniMapTexture  = 0;
    int          m_miniMapSize     = 196;
    float        m_lastMiniMapUpdate = 0.0f;

    void renderCardinalPanel(Renderer& renderer, Camera& camera,
                             ChunkedTerrain& terrain, float fps, float time);
    void renderTabWorldSettings(Renderer& renderer, Camera& camera,
                                ChunkedTerrain& terrain);
    void renderTabPlayer();
    void renderTabNPC();
    void renderBottomBar(float fps, int chunks, int verts);
    void renderMiniMap(Camera& camera, ChunkedTerrain& terrain, float time);
    void renderPlayHUD();
    void renderPauseMenu();

    void updateNoiseTexture(ChunkedTerrain& terrain);
    void updateMiniMapTexture(ChunkedTerrain& terrain, float centerX, float centerZ);
    void applySpaceTheme();
};

} // namespace Engine
