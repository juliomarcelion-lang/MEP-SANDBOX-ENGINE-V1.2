#include "ui/UIManager.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <vector>

namespace Engine {

// ────────────────────────────────────────────────────────────────
UIManager::UIManager() {}
UIManager::~UIManager() { shutdown(); }

void UIManager::init(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    // Do NOT enable NavEnableKeyboard – it consumes Tab/arrows before the engine sees them
    (void)io;
    applySpaceTheme();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    m_initialized = true;
}

void UIManager::shutdown() {
    if (!m_initialized) return;
    if (m_noiseTexture) { glDeleteTextures(1, &m_noiseTexture); m_noiseTexture = 0; }
    if (m_miniMapTexture) { glDeleteTextures(1, &m_miniMapTexture); m_miniMapTexture = 0; }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    m_initialized = false;
}

void UIManager::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UIManager::endFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool UIManager::wantsMouse()    const { return ImGui::GetIO().WantCaptureMouse; }
bool UIManager::wantsKeyboard() const { return ImGui::GetIO().WantCaptureKeyboard; }

// ────────────────────────────────────────────────────────────────
void UIManager::render(Renderer& renderer, Camera& camera,
                       ChunkedTerrain& terrain, float fps, float time) {
    renderCardinalPanel(renderer, camera, terrain, fps, time);
    renderBottomBar(fps, terrain.getVisibleChunkCount(), terrain.getTotalVertexCount());
    renderMiniMap(camera, terrain, time);
    if (playModeActive) {
        renderPlayHUD();
        if (playMenuOpen) renderPauseMenu();
    }
}

// ════════════════ CARDINAL PANEL ════════════════════════════════
void UIManager::renderCardinalPanel(Renderer& renderer, Camera& camera,
                                     ChunkedTerrain& terrain, float fps, float time) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + 8, vp->WorkPos.y + 8), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(m_panelWidth, vp->WorkSize.y - 50), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(260, 200), ImVec2(460, 2000));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 8));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.05f, 0.07f, 0.93f));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, ImVec4(0.06f, 0.06f, 0.10f, 1.0f));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoFocusOnAppearing;
    bool open = true;
    if (ImGui::Begin("Planet Engine Cardinal", &open, flags)) {

        // ── Header ──────────────────────────────────────────────
        ImGui::TextColored(ImVec4(0.45f, 0.70f, 1.0f, 1.0f), "Planet Engine");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.9f, 0.6f, 0.1f, 1.0f), "Cardinal");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 60);

        // FPS with color
        ImVec4 fpsCol = fps >= 30 ? ImVec4(0.2f, 1.0f, 0.3f, 1.0f)
                      : fps >= 15 ? ImVec4(1.0f, 0.9f, 0.2f, 1.0f)
                                  : ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
        ImGui::TextColored(fpsCol, "%.0f fps", fps);
        ImGui::Separator();
        ImGui::Spacing();

        // ── Tab bar ─────────────────────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_Tab,         ImVec4(0.07f, 0.09f, 0.14f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_TabHovered,  ImVec4(0.18f, 0.30f, 0.55f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_TabSelected, ImVec4(0.14f, 0.26f, 0.50f, 1.0f));

        if (ImGui::BeginTabBar("##CardinalTabs", ImGuiTabBarFlags_None)) {
            if (ImGui::BeginTabItem("World Settings")) {
                ImGui::Spacing();
                renderTabWorldSettings(renderer, camera, terrain);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Player")) {
                ImGui::Spacing();
                renderTabPlayer();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("NPC")) {
                ImGui::Spacing();
                renderTabNPC();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        ImGui::PopStyleColor(3);
    }
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

// ════════════════ TAB: WORLD SETTINGS ═══════════════════════════
void UIManager::renderTabWorldSettings(Renderer& renderer, Camera& camera,
                                        ChunkedTerrain& terrain) {
    auto& s = terrain.getSettings();

    // ── Noise / Seed ────────────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "World Generation");
    ImGui::Separator();

    ImGui::SetNextItemWidth(-1);
    if (ImGui::SliderInt("##Seed", &s.seed, 0, 99999)) {
        m_regenTerrain  = true;
        m_noiseTexDirty = true;
    }
    ImGui::TextDisabled("Seed: %d", s.seed);
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 88);

    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.10f, 0.30f, 0.60f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.40f, 0.75f, 1.0f));
    if (ImGui::Button("Randomise", ImVec2(86, 22))) {
        s.seed          = rand() % 100000;
        m_regenTerrain  = true;
        m_noiseTexDirty = true;
    }
    ImGui::PopStyleColor(2);

    ImGui::Spacing();

    // ── Chunk Render Distance ────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Render Distance");
    ImGui::Separator();

    ImGui::SetNextItemWidth(-1);
    if (ImGui::SliderFloat("##RenderDist", &s.renderDistance, 96.0f, 1400.0f, "%.0f units")) {
        renderDistance = s.renderDistance;
        // Non-linear split keeps high detail near camera and smooths LOD transitions.
        s.lodDistances[0] = s.renderDistance * 0.22f;
        s.lodDistances[1] = s.renderDistance * 0.46f;
        s.lodDistances[2] = s.renderDistance * 0.72f;
        s.lodDistances[3] = s.renderDistance;
    }

    // Visual fill bar
    float frac = (s.renderDistance - 96.0f) / (1400.0f - 96.0f);
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.15f, 0.55f, 0.90f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,       ImVec4(0.10f, 0.12f, 0.16f, 1.0f));
    ImGui::ProgressBar(frac, ImVec2(-1, 6), "");
    ImGui::PopStyleColor(2);

    // Close/Far chunk readout
    ImGui::TextDisabled("LOD1: %.0f  LOD2: %.0f  LOD3: %.0f  LOD4: %.0f",
                        s.lodDistances[0], s.lodDistances[1],
                        s.lodDistances[2], s.lodDistances[3]);

    ImGui::Spacing();

    // ── Terrain Shape ───────────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Terrain Shape");
    ImGui::Separator();

    if (ImGui::SliderFloat("Height Scale",  &s.heightScale,      2.0f,  80.0f, "%.1f")) m_regenTerrain = true;
    if (ImGui::SliderFloat("Erosion",       &s.erosionStrength,  0.0f,  1.0f,  "%.2f")) m_regenTerrain = true;
    if (ImGui::SliderFloat("Plateau",       &s.plateauFactor,    0.0f,  1.0f,  "%.2f")) m_regenTerrain = true;
    if (ImGui::SliderFloat("Ridge Weight",  &s.ridgeWeight,      0.0f,  1.0f,  "%.2f")) { m_regenTerrain = true; m_noiseTexDirty = true; }
    if (ImGui::SliderInt(  "Octaves",       &s.noiseOctaves,     1,     10))             { m_regenTerrain = true; m_noiseTexDirty = true; }
    if (ImGui::SliderFloat("Frequency",     &s.noiseFrequency,   0.001f, 0.05f, "%.4f")) { m_regenTerrain = true; m_noiseTexDirty = true; }

    ImGui::Spacing();

    // ── Biome Levels ────────────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Biome Levels");
    ImGui::Separator();

    if (ImGui::SliderFloat("Water Level", &m_waterLevel, -10.0f, 10.0f, "%.1f")) {
        renderer.setWaterLevel(m_waterLevel);
    }
    if (ImGui::SliderFloat("Snow Level",  &m_snowLevel, 5.0f, 60.0f, "%.1f")) {
        renderer.setSnowLevel(m_snowLevel);
    }

    ImGui::Spacing();

    // ── Environment Cycle ───────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Environment");
    ImGui::Separator();
    ImGui::SliderFloat("Day Length (sec)", &dayLengthSeconds, 30.0f, 900.0f, "%.0f");

    ImGui::Spacing();

    // ── Lighting ────────────────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Sun Direction");
    ImGui::Separator();

    bool lc = false;
    if (ImGui::SliderFloat("Azimuth",   &m_lightAngleH, -1.0f, 1.0f, "%.2f")) lc = true;
    if (ImGui::SliderFloat("Altitude",  &m_lightAngleV,  0.1f, 1.0f, "%.2f")) lc = true;
    if (lc) renderer.setLightDir(Vec3(m_lightAngleH, m_lightAngleV, 0.35f));

    ImGui::Spacing();

    // ── View Options ────────────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "View Options");
    ImGui::Separator();

    ImGui::Checkbox("Show Grid",        &showGrid);
    ImGui::SameLine();
    ImGui::Checkbox("Wireframe",        &showWireframe);
    ImGui::Checkbox("2D MiniMap Overlay", &showMiniMap);
    ImGui::Checkbox("VSync", &vsyncEnabled);

    ImGui::Spacing();

    // ── GPU / Performance ───────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "GPU Info");
    ImGui::Separator();
    ImGui::TextDisabled("Vendor  : %s", gpuVendor.c_str());
    ImGui::TextDisabled("GPU     : %s", gpuRenderer.c_str());
    ImGui::TextDisabled("OpenGL  : %s", gpuVersion.c_str());
    if (gpuTotalMemMB > 0)
        ImGui::TextDisabled("VRAM    : %d MB", gpuTotalMemMB);
    ImGui::TextDisabled("Legacy Profile: %s", legacyGpuMode ? "ON" : "OFF");

    ImGui::Spacing();

    // ── Noise Map Preview ───────────────────────────────────────
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Noise Map");
    ImGui::Separator();

    if (m_noiseTexDirty) { updateNoiseTexture(terrain); m_noiseTexDirty = false; }
    if (m_noiseTexture) {
        float w = ImGui::GetContentRegionAvail().x;
        ImGui::Image(ImTextureRef((ImTextureID)(intptr_t)m_noiseTexture), ImVec2(w, w));
    }

    ImGui::Spacing();

    // ── Regenerate ──────────────────────────────────────────────
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.10f, 0.45f, 0.20f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.55f, 0.28f, 1.0f));
    if (ImGui::Button("Load / Regenerate World", ImVec2(-1, 32))) {
        m_regenTerrain  = true;
        m_noiseTexDirty = true;
    }
    ImGui::PopStyleColor(2);

    ImGui::Spacing();
    ImGui::TextDisabled("Loaded chunks: %d", terrain.getVisibleChunkCount());
    ImGui::TextDisabled("~%d triangles", terrain.getTotalVertexCount() / 3);
}

// ════════════════ TAB: PLAYER ═══════════════════════════════════
void UIManager::renderTabPlayer() {
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Player Controls");
    ImGui::Separator();
    ImGui::SliderFloat("Walk Speed", &playWalkSpeed, 2.0f, 40.0f, "%.1f");
    ImGui::SliderFloat("Sprint Mult", &playSprintMultiplier, 1.0f, 5.0f, "%.2f");
    ImGui::SliderFloat("Jump Velocity", &playJumpVelocity, 2.0f, 20.0f, "%.1f");
    ImGui::SliderFloat("Gravity", &playGravity, 5.0f, 60.0f, "%.1f");

    ImGui::Spacing();
    if (ImGui::BeginTabBar("##PlayerSubtabs")) {
        if (ImGui::BeginTabItem("Stats")) {
            ImGui::Text("Level %d", playerLevel);
            ImGui::SameLine();
            ImGui::TextDisabled("XP: %d", playerXP);
            ImGui::TextDisabled("Stat Points: %d", playerStatPoints);
            ImGui::TextDisabled("Energy Points: %d", playerEnergyPoints);

            ImGui::SliderFloat("Max Health", &playerMaxHealth, 50.0f, 300.0f, "%.0f");
            ImGui::SliderFloat("Max Energy", &playerMaxEnergy, 50.0f, 300.0f, "%.0f");
            ImGui::SliderFloat("Max Stamina", &playerMaxStamina, 50.0f, 300.0f, "%.0f");

            if (ImGui::Button("Spend 1 Point -> Energy Range", ImVec2(-1, 24))) {
                requestAddEnergyPoint = true;
            }
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Skill")) {
            ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "Spear Drone (Toggle: E)");
            ImGui::Separator();
            ImGui::TextDisabled("State: %s", spearActive ? "ACTIVE" : "INACTIVE");
            ImGui::SliderFloat("Base Range", &spearBaseRange, 4.0f, 40.0f, "%.1f");
            ImGui::SliderFloat("Range / Energy Point", &spearRangePerEnergyPoint, 0.5f, 6.0f, "%.1f");
            ImGui::SliderFloat("Damage", &spearDamage, 4.0f, 80.0f, "%.1f");
            ImGui::SliderFloat("Energy Drain / Sec", &spearEnergyDrainPerSec, 1.0f, 40.0f, "%.1f");
            float totalRange = spearBaseRange + playerEnergyPoints * spearRangePerEnergyPoint;
            ImGui::TextDisabled("Current Effective Range: %.1f", totalRange);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Inventory")) {
            ImGui::TextDisabled("Inventory slots will appear here.");
            ImGui::BulletText("Starter Spear Core");
            ImGui::BulletText("Energy Cell x3");
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Settings")) {
            ImGui::Checkbox("World Paused", &worldPaused);
            ImGui::TextDisabled("Open/close play menu with M.");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

// ════════════════ TAB: NPC ══════════════════════════════════════
void UIManager::renderTabNPC() {
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "NPC / Spawner Controls");
    ImGui::Separator();
    ImGui::Text("Active NPCs: %d", activeNpcCount);

    ImGui::SliderInt("Spawn Base Count", &npcSpawnBaseCount, 1, 20);
    ImGui::SliderInt("NPC Per Base", &npcPerBase, 1, 8);
    ImGui::SliderFloat("Aggro Range", &npcAggroRange, 5.0f, 80.0f, "%.1f");
    ImGui::SliderFloat("Attack Range", &npcAttackRange, 1.0f, 8.0f, "%.1f");
    ImGui::SliderFloat("NPC Damage", &npcDamage, 1.0f, 40.0f, "%.1f");
    ImGui::SliderFloat("NPC Move Speed", &npcMoveSpeed, 1.0f, 20.0f, "%.1f");
    ImGui::Checkbox("Aggressive", &npcAggressive);

    ImGui::Spacing();
    if (ImGui::Button("Respawn Random Spawn Bases", ImVec2(-1, 26))) {
        requestRespawnNpcBases = true;
    }
    if (ImGui::Button("Spawn NPC Wave", ImVec2(-1, 26))) {
        requestSpawnNpcs = true;
    }
    if (ImGui::Button("Clear NPCs", ImVec2(-1, 26))) {
        requestClearNpcs = true;
    }
}

// ────────────────────────────────────────────────────────────────
void UIManager::renderBottomBar(float fps, int chunks, int verts) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    float h = 26.0f;
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y - h));
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, h));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 4));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.03f, 0.04f, 0.06f, 0.96f));

    if (ImGui::Begin("##BottomBar", nullptr, flags)) {
        ImGui::TextDisabled("LMB Drag: Rotate Globe");
        ImGui::SameLine();
        ImGui::TextDisabled("|  Tab: Globe <-> Terrain");
        ImGui::SameLine();
        ImGui::TextDisabled("|  F3: Play Mode");
        ImGui::SameLine();
        ImGui::TextDisabled("|  RMB: Free Cam");
        ImGui::SameLine();
        ImGui::TextDisabled("|  WASD: Move");
        ImGui::SameLine(ImGui::GetWindowWidth() - 220);
        ImGui::TextDisabled("Chunks: %d  ~%d tris  |  Planet Engine Cardinal", chunks, verts / 3);
    }
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

// ────────────────────────────────────────────────────────────────
void UIManager::updateNoiseTexture(ChunkedTerrain& terrain) {
    int sz = m_noisePreviewSz;
    std::vector<float>         heights(sz * sz);
    std::vector<unsigned char> pixels(sz * sz * 3);
    float scale = 4.0f;
    float mn = 1e9f, mx = -1e9f;

    for (int y = 0; y < sz; y++) for (int x = 0; x < sz; x++) {
        float h = terrain.sampleHeight((x - sz / 2.0f) * scale, (y - sz / 2.0f) * scale);
        heights[y * sz + x] = h;
        if (h < mn) mn = h;
        if (h > mx) mx = h;
    }

    float range = (mx - mn) < 0.01f ? 1.0f : mx - mn;
    auto& s = terrain.getSettings();

    for (int y = 0; y < sz; y++) for (int x = 0; x < sz; x++) {
        float raw = heights[y * sz + x];
        float h   = (raw - mn) / range;
        int idx   = (y * sz + x) * 3;

        if (raw < s.heightScale * 0.15f) {
            // Deep water
            pixels[idx+0] = 20;  pixels[idx+1] = 50;  pixels[idx+2] = 130;
        } else if (raw < s.heightScale * 0.22f) {
            // Shallow water
            pixels[idx+0] = 40;  pixels[idx+1] = 90;  pixels[idx+2] = 160;
        } else if (raw < s.heightScale * 0.30f) {
            // Beach/sand
            pixels[idx+0] = 190; pixels[idx+1] = 175; pixels[idx+2] = 130;
        } else if (raw < s.heightScale * 0.60f) {
            // Grassland
            unsigned char g = (unsigned char)(80 + h * 60);
            pixels[idx+0] = 50;  pixels[idx+1] = g;   pixels[idx+2] = 40;
        } else if (raw < s.heightScale * 0.80f) {
            // Rock
            unsigned char v = (unsigned char)(120 + h * 80);
            pixels[idx+0] = v;   pixels[idx+1] = v-10; pixels[idx+2] = v-20;
        } else {
            // Snow cap
            pixels[idx+0] = 230; pixels[idx+1] = 235; pixels[idx+2] = 245;
        }
    }

    if (!m_noiseTexture) glGenTextures(1, &m_noiseTexture);
    glBindTexture(GL_TEXTURE_2D, m_noiseTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, sz, sz, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

void UIManager::updateMiniMapTexture(ChunkedTerrain& terrain, float centerX, float centerZ) {
    const int sz = m_miniMapSize;
    std::vector<unsigned char> pixels(sz * sz * 3, 0);
    const float worldSpan = 480.0f; // map width in world units
    const float step = worldSpan / static_cast<float>(sz);

    auto& s = terrain.getSettings();
    float maxH = std::max(1.0f, s.heightScale);

    for (int y = 0; y < sz; ++y) {
        for (int x = 0; x < sz; ++x) {
            float wx = centerX + (x - sz * 0.5f) * step;
            float wz = centerZ + (y - sz * 0.5f) * step;
            float h = terrain.sampleHeight(wx, wz);

            int idx = (y * sz + x) * 3;
            if (h < -1.0f) {
                pixels[idx + 0] = 22;  pixels[idx + 1] = 64;  pixels[idx + 2] = 150;
            } else if (h < 1.0f) {
                pixels[idx + 0] = 60;  pixels[idx + 1] = 110; pixels[idx + 2] = 175;
            } else if (h < 3.0f) {
                pixels[idx + 0] = 180; pixels[idx + 1] = 165; pixels[idx + 2] = 118;
            } else if (h < maxH * 0.55f) {
                pixels[idx + 0] = 58;  pixels[idx + 1] = 135; pixels[idx + 2] = 52;
            } else if (h < maxH * 0.82f) {
                pixels[idx + 0] = 120; pixels[idx + 1] = 110; pixels[idx + 2] = 100;
            } else {
                pixels[idx + 0] = 230; pixels[idx + 1] = 235; pixels[idx + 2] = 244;
            }
        }
    }

    // Player/camera marker at map center
    int cx = sz / 2;
    int cy = sz / 2;
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            int x = cx + dx;
            int y = cy + dy;
            if (x < 0 || x >= sz || y < 0 || y >= sz) continue;
            int idx = (y * sz + x) * 3;
            pixels[idx + 0] = 255;
            pixels[idx + 1] = 70;
            pixels[idx + 2] = 70;
        }
    }

    if (!m_miniMapTexture) glGenTextures(1, &m_miniMapTexture);
    glBindTexture(GL_TEXTURE_2D, m_miniMapTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, sz, sz, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

void UIManager::renderMiniMap(Camera& camera, ChunkedTerrain& terrain, float time) {
    if (!showMiniMap) return;

    if ((time - m_lastMiniMapUpdate) > 0.15f || !m_miniMapTexture) {
        Vec3 p = camera.getPosition();
        updateMiniMapTexture(terrain, p.x, p.z);
        m_lastMiniMapUpdate = time;
    }

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImVec2 size(210.0f, 242.0f);
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x - size.x - 10.0f, vp->WorkPos.y + 10.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoFocusOnAppearing;

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.03f, 0.05f, 0.08f, 0.86f));
    if (ImGui::Begin("##MiniMap", nullptr, flags)) {
        ImGui::TextColored(ImVec4(0.55f, 0.80f, 1.0f, 1.0f), "2D Terrain Map");
        ImGui::Separator();
        if (m_miniMapTexture) {
            ImVec2 imgSz(194.0f, 194.0f);
            ImGui::Image(ImTextureRef((ImTextureID)(intptr_t)m_miniMapTexture), imgSz);
        }
        ImGui::TextDisabled("Red dot: camera/player");
    }
    ImGui::End();
    ImGui::PopStyleColor();
}

void UIManager::renderPlayHUD() {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + 12.0f, vp->WorkPos.y + vp->WorkSize.y - 128.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(300.0f, 106.0f), ImGuiCond_Always);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar;

    if (ImGui::Begin("##PlayHUD", nullptr, flags)) {
        ImGui::TextDisabled("PLAY HUD");
        ImGui::ProgressBar(playerHealth / std::max(1.0f, playerMaxHealth), ImVec2(-1, 12), "Health");
        ImGui::ProgressBar(playerEnergy / std::max(1.0f, playerMaxEnergy), ImVec2(-1, 12), "Energy");
        ImGui::ProgressBar(playerStamina / std::max(1.0f, playerMaxStamina), ImVec2(-1, 12), "Stamina");
        ImGui::TextDisabled("Spear: %s  |  E Toggle  |  M Menu", spearActive ? "ON" : "OFF");
    }
    ImGui::End();
}

void UIManager::renderPauseMenu() {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.5f - 270.0f, vp->WorkPos.y + 70.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(540.0f, 460.0f), ImGuiCond_Always);
    bool open = playMenuOpen;
    if (ImGui::Begin("Play Menu", &open, ImGuiWindowFlags_NoCollapse)) {
        ImGui::Checkbox("Pause World", &worldPaused);
        if (ImGui::BeginTabBar("##PauseTabs")) {
            if (ImGui::BeginTabItem("Player")) {
                if (ImGui::BeginTabBar("##PausePlayerSub")) {
                    if (ImGui::BeginTabItem("Stats")) {
                        ImGui::Text("Level %d", playerLevel);
                        ImGui::Text("XP %d", playerXP);
                        ImGui::Text("Health %.0f / %.0f", playerHealth, playerMaxHealth);
                        ImGui::Text("Energy %.0f / %.0f", playerEnergy, playerMaxEnergy);
                        ImGui::Text("Stamina %.0f / %.0f", playerStamina, playerMaxStamina);
                        ImGui::Text("Stat Points: %d", playerStatPoints);
                        ImGui::Text("Energy Points: %d", playerEnergyPoints);
                        if (ImGui::Button("Spend 1 Point -> Energy Range", ImVec2(-1, 24))) {
                            requestAddEnergyPoint = true;
                        }
                        ImGui::EndTabItem();
                    }
                    if (ImGui::BeginTabItem("Skill")) {
                        ImGui::TextDisabled("Spear Drone");
                        ImGui::SliderFloat("Base Range", &spearBaseRange, 4.0f, 40.0f, "%.1f");
                        ImGui::SliderFloat("Range / Energy Point", &spearRangePerEnergyPoint, 0.5f, 6.0f, "%.1f");
                        ImGui::SliderFloat("Damage", &spearDamage, 4.0f, 80.0f, "%.1f");
                        ImGui::SliderFloat("Energy Drain / Sec", &spearEnergyDrainPerSec, 1.0f, 40.0f, "%.1f");
                        ImGui::Text("Current Range: %.1f", spearBaseRange + playerEnergyPoints * spearRangePerEnergyPoint);
                        ImGui::EndTabItem();
                    }
                    ImGui::EndTabBar();
                }
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Inventory")) {
                ImGui::BulletText("Spear Core");
                ImGui::BulletText("Med Pack");
                ImGui::BulletText("Energy Cell");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Settings")) {
                ImGui::Checkbox("VSync", &vsyncEnabled);
                ImGui::Checkbox("World Paused", &worldPaused);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();
    playMenuOpen = open;
}

// ────────────────────────────────────────────────────────────────
void UIManager::applySpaceTheme() {
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding    = 8.0f;
    st.FrameRounding     = 4.0f;
    st.GrabRounding      = 3.0f;
    st.TabRounding       = 5.0f;
    st.ScrollbarRounding = 4.0f;
    st.WindowBorderSize  = 1.0f;
    st.FrameBorderSize   = 0.0f;
    st.WindowPadding     = ImVec2(10, 10);
    st.FramePadding      = ImVec2(6, 4);
    st.ItemSpacing       = ImVec2(8, 6);
    st.TabBarBorderSize  = 1.0f;

    ImVec4* c = st.Colors;
    // Near-black space background
    c[ImGuiCol_WindowBg]            = ImVec4(0.04f, 0.05f, 0.07f, 0.93f);
    c[ImGuiCol_ChildBg]             = ImVec4(0.05f, 0.06f, 0.08f, 1.00f);
    c[ImGuiCol_PopupBg]             = ImVec4(0.05f, 0.06f, 0.09f, 0.96f);
    c[ImGuiCol_Border]              = ImVec4(0.16f, 0.20f, 0.28f, 0.70f);
    c[ImGuiCol_FrameBg]             = ImVec4(0.09f, 0.11f, 0.16f, 1.00f);
    c[ImGuiCol_FrameBgHovered]      = ImVec4(0.14f, 0.18f, 0.26f, 1.00f);
    c[ImGuiCol_FrameBgActive]       = ImVec4(0.18f, 0.24f, 0.35f, 1.00f);
    c[ImGuiCol_TitleBg]             = ImVec4(0.04f, 0.05f, 0.08f, 1.00f);
    c[ImGuiCol_TitleBgActive]       = ImVec4(0.06f, 0.08f, 0.13f, 1.00f);
    c[ImGuiCol_MenuBarBg]           = ImVec4(0.06f, 0.07f, 0.10f, 1.00f);
    c[ImGuiCol_ScrollbarBg]         = ImVec4(0.04f, 0.05f, 0.07f, 1.00f);
    c[ImGuiCol_ScrollbarGrab]       = ImVec4(0.18f, 0.22f, 0.32f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered]= ImVec4(0.24f, 0.30f, 0.44f, 1.00f);
    c[ImGuiCol_CheckMark]           = ImVec4(0.30f, 0.60f, 1.00f, 1.00f);
    c[ImGuiCol_SliderGrab]          = ImVec4(0.24f, 0.50f, 0.90f, 1.00f);
    c[ImGuiCol_SliderGrabActive]    = ImVec4(0.32f, 0.60f, 1.00f, 1.00f);
    c[ImGuiCol_Button]              = ImVec4(0.10f, 0.14f, 0.22f, 1.00f);
    c[ImGuiCol_ButtonHovered]       = ImVec4(0.16f, 0.22f, 0.38f, 1.00f);
    c[ImGuiCol_ButtonActive]        = ImVec4(0.22f, 0.34f, 0.56f, 1.00f);
    c[ImGuiCol_Header]              = ImVec4(0.12f, 0.16f, 0.26f, 1.00f);
    c[ImGuiCol_HeaderHovered]       = ImVec4(0.18f, 0.24f, 0.40f, 1.00f);
    c[ImGuiCol_HeaderActive]        = ImVec4(0.22f, 0.30f, 0.50f, 1.00f);
    c[ImGuiCol_Separator]           = ImVec4(0.12f, 0.16f, 0.24f, 1.00f);
    c[ImGuiCol_Tab]                 = ImVec4(0.07f, 0.09f, 0.14f, 1.00f);
    c[ImGuiCol_TabHovered]          = ImVec4(0.18f, 0.30f, 0.55f, 1.00f);
    c[ImGuiCol_TabSelected]         = ImVec4(0.14f, 0.26f, 0.50f, 1.00f);
    c[ImGuiCol_TabDimmed]           = ImVec4(0.05f, 0.07f, 0.11f, 1.00f);
    c[ImGuiCol_TabDimmedSelected]   = ImVec4(0.10f, 0.18f, 0.34f, 1.00f);
    c[ImGuiCol_TextDisabled]        = ImVec4(0.35f, 0.42f, 0.55f, 1.00f);
}

} // namespace Engine
