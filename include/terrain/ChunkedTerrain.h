#pragma once
#include "math/Vec3.h"
#include "render/Mesh.h"
#include <vector>
#include <unordered_map>
#include <memory>

namespace Engine {

class Renderer;
class Camera;

struct TerrainChunk {
    int cx, cz;               // chunk coordinates
    int lod;                   // current LOD level (0 = highest detail)
    std::unique_ptr<Mesh> mesh;
    Vec3 center;               // world-space center
    bool visible;
};

struct TerrainSettings {
    float chunkSize = 64.0f;
    float heightScale = 20.0f;
    int baseResolution = 32;   // verts per chunk at LOD 0
    int lodLevels = 4;
    float renderDistance = 256.0f;
    float lodDistances[4] = {64.0f, 128.0f, 192.0f, 256.0f};
    int maxChunkBuildsPerFrame = 4;

    // Noise parameters
    int seed = 42;
    int noiseOctaves = 7;
    float noiseFrequency = 0.006f;
    float noiseLacunarity = 2.1f;
    float noisePersistence = 0.45f;
    float ridgeWeight = 0.35f;
    float continentalScale = 0.003f;
    float detailScale = 0.025f;
    float erosionStrength = 0.4f;
    float plateauFactor = 0.2f;
};

class ChunkedTerrain {
public:
    ChunkedTerrain();
    ~ChunkedTerrain();

    void init(const TerrainSettings& settings);
    void update(const Vec3& cameraPos);
    void render(Renderer& renderer, float time);
    void render(Renderer& renderer, const Camera& camera, float time);  // with frustum culling
    void regenerate();

    TerrainSettings& getSettings() { return m_settings; }
    const TerrainSettings& getSettings() const { return m_settings; }

    int getVisibleChunkCount() const;
    int getTotalVertexCount() const;

    // Noise map access for UI preview
    float sampleHeight(float worldX, float worldZ) const;

private:
    TerrainSettings m_settings;
    std::unordered_map<uint64_t, std::unique_ptr<TerrainChunk>> m_chunks;

    uint64_t chunkKey(int cx, int cz) const;
    void generateChunk(int cx, int cz, int lod);
    int computeLOD(float dist) const;
    float getHeight(float x, float z) const;
    float smoothNoise(float x, float z) const;
    float fbm(float x, float z, int octaves) const;
    float ridgedNoise(float x, float z, int octaves) const;
};

} // namespace Engine
