#include "terrain/ChunkedTerrain.h"
#include "render/Renderer.h"
#include "render/Camera.h"
#include <cmath>
#include <algorithm>

namespace Engine {

ChunkedTerrain::ChunkedTerrain() {}
ChunkedTerrain::~ChunkedTerrain() {}

void ChunkedTerrain::init(const TerrainSettings& settings) {
    m_settings = settings;
    m_chunks.clear();
}

uint64_t ChunkedTerrain::chunkKey(int cx, int cz) const {
    uint32_t ux = static_cast<uint32_t>(cx + 0x7FFF);
    uint32_t uz = static_cast<uint32_t>(cz + 0x7FFF);
    return (static_cast<uint64_t>(ux) << 32) | static_cast<uint64_t>(uz);
}

float ChunkedTerrain::smoothNoise(float x, float z) const {
    float ix = std::floor(x), iz = std::floor(z);
    float fx = x - ix, fz = z - iz;
    fx = fx * fx * (3.0f - 2.0f * fx);
    fz = fz * fz * (3.0f - 2.0f * fz);

    auto h = [&](float px, float pz) -> float {
        float n = std::sin((px + m_settings.seed * 0.1f) * 127.1f + pz * 311.7f) * 43758.5453f;
        return n - std::floor(n);
    };

    float a = h(ix, iz);
    float b = h(ix + 1, iz);
    float c = h(ix, iz + 1);
    float d = h(ix + 1, iz + 1);
    return a + (b - a) * fx + (c - a) * fz + (a - b - c + d) * fx * fz;
}

float ChunkedTerrain::fbm(float x, float z, int octaves) const {
    float value = 0.0f, amp = 1.0f, freq = 1.0f, maxVal = 0.0f;
    for (int i = 0; i < octaves; i++) {
        value += amp * smoothNoise(x * freq, z * freq);
        maxVal += amp;
        amp *= m_settings.noisePersistence;
        freq *= m_settings.noiseLacunarity;
    }
    return value / maxVal;
}

float ChunkedTerrain::ridgedNoise(float x, float z, int octaves) const {
    float value = 0.0f, amp = 1.0f, freq = 1.0f, maxVal = 0.0f;
    for (int i = 0; i < octaves; i++) {
        float n = smoothNoise(x * freq + 100.0f, z * freq + 100.0f);
        n = 1.0f - std::abs(n * 2.0f - 1.0f);
        n = n * n;
        value += amp * n;
        maxVal += amp;
        amp *= m_settings.noisePersistence;
        freq *= m_settings.noiseLacunarity;
    }
    return value / maxVal;
}

float ChunkedTerrain::getHeight(float x, float z) const {
    // Continental base shape
    float continental = fbm(x * m_settings.continentalScale, z * m_settings.continentalScale, m_settings.noiseOctaves);
    
    // Detail noise
    float detail = fbm(x * m_settings.detailScale + 50.0f, z * m_settings.detailScale + 50.0f, 4);
    
    // Ridged mountains
    float ridged = ridgedNoise(x * m_settings.noiseFrequency, z * m_settings.noiseFrequency, 5);
    
    // Erosion-like effect: use noise to modulate ridge intensity
    float erosion = fbm(x * 0.01f + 200.0f, z * 0.01f + 200.0f, 3);
    float ridgeModulated = ridged * (0.5f + erosion * 0.5f);
    
    // Combine layers
    float h = continental * (1.0f - m_settings.ridgeWeight - 0.15f)
            + detail * 0.15f
            + ridgeModulated * m_settings.ridgeWeight;
    
    // Plateau effect
    if (m_settings.plateauFactor > 0.0f) {
        float plateauNoise = fbm(x * 0.005f + 300.0f, z * 0.005f + 300.0f, 3);
        float plateauMask = std::max(0.0f, plateauNoise - 0.5f) * 2.0f;
        float plateauH = std::round(h * 3.0f) / 3.0f;
        h = h + (plateauH - h) * plateauMask * m_settings.plateauFactor;
    }
    
    // Erosion: reduce sharp peaks based on slope estimation (cheap 2-octave approximation)
    if (m_settings.erosionStrength > 0.0f) {
        float eps = 2.0f;
        float hL = fbm((x - eps) * m_settings.continentalScale, z * m_settings.continentalScale, 2);
        float hR = fbm((x + eps) * m_settings.continentalScale, z * m_settings.continentalScale, 2);
        float hU = fbm(x * m_settings.continentalScale, (z - eps) * m_settings.continentalScale, 2);
        float hD = fbm(x * m_settings.continentalScale, (z + eps) * m_settings.continentalScale, 2);
        float slope = std::sqrt((hR - hL) * (hR - hL) + (hD - hU) * (hD - hU)) / (2.0f * eps);
        float erosionFactor = std::min(slope * m_settings.erosionStrength * 5.0f, 0.3f);
        h -= erosionFactor;
    }
    
    h = h * 2.0f - 1.0f;
    return h * m_settings.heightScale;
}

float ChunkedTerrain::sampleHeight(float worldX, float worldZ) const {
    return getHeight(worldX, worldZ);
}

int ChunkedTerrain::computeLOD(float dist) const {
    for (int i = 0; i < m_settings.lodLevels; i++) {
        if (dist < m_settings.lodDistances[i]) return i;
    }
    return m_settings.lodLevels - 1;
}

void ChunkedTerrain::generateChunk(int cx, int cz, int lod) {
    int resolution = std::max(4, m_settings.baseResolution >> lod);
    float chunkWorldX = cx * m_settings.chunkSize;
    float chunkWorldZ = cz * m_settings.chunkSize;
    float step = m_settings.chunkSize / static_cast<float>(resolution - 1);

    // ── Cache heights in a (resolution+2) grid so normals never re-call getHeight ──
    int gridW = resolution + 2;  // 1-cell border on each side
    std::vector<float> heightCache(static_cast<size_t>(gridW * gridW));
    for (int gz = 0; gz < gridW; gz++) {
        for (int gx = 0; gx < gridW; gx++) {
            float px = chunkWorldX + (gx - 1) * step;
            float pz = chunkWorldZ + (gz - 1) * step;
            heightCache[static_cast<size_t>(gz * gridW + gx)] = getHeight(px, pz);
        }
    }

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(static_cast<size_t>(resolution * resolution));
    indices.reserve(static_cast<size_t>((resolution - 1) * (resolution - 1) * 6));

    for (int z = 0; z < resolution; z++) {
        for (int x = 0; x < resolution; x++) {
            float px = chunkWorldX + x * step;
            float pz = chunkWorldZ + z * step;

            // Grid indices offset by +1 for the border
            int gx = x + 1;
            int gz = z + 1;
            float h  = heightCache[static_cast<size_t>(gz * gridW + gx)];
            float hL = heightCache[static_cast<size_t>(gz * gridW + (gx - 1))];
            float hR = heightCache[static_cast<size_t>(gz * gridW + (gx + 1))];
            float hD = heightCache[static_cast<size_t>((gz - 1) * gridW + gx)];
            float hU = heightCache[static_cast<size_t>((gz + 1) * gridW + gx)];
            Vec3 normal = Vec3(hL - hR, 2.0f * step, hD - hU).normalized();

            vertices.push_back({Vec3(px, h, pz), normal, Vec3(1, 1, 1)});
        }
    }

    for (int z = 0; z < resolution - 1; z++) {
        for (int x = 0; x < resolution - 1; x++) {
            unsigned int i0 = static_cast<unsigned int>(z * resolution + x);
            unsigned int i1 = i0 + 1;
            unsigned int i2 = i0 + static_cast<unsigned int>(resolution);
            unsigned int i3 = i2 + 1;
            indices.push_back(i0); indices.push_back(i2); indices.push_back(i1);
            indices.push_back(i1); indices.push_back(i2); indices.push_back(i3);
        }
    }

    // Add border skirts to hide cracks between chunks with mismatched LOD.
    // This is a robust visual fix for T-junction seams.
    const float skirtDepth = std::max(2.0f, m_settings.heightScale * 0.25f);
    auto addSkirtSegment = [&](unsigned int topA, unsigned int topB) {
        Vertex a = vertices[topA];
        Vertex b = vertices[topB];
        a.position.y -= skirtDepth;
        b.position.y -= skirtDepth;

        unsigned int bottomA = static_cast<unsigned int>(vertices.size());
        vertices.push_back(a);
        unsigned int bottomB = static_cast<unsigned int>(vertices.size());
        vertices.push_back(b);

        indices.push_back(topA);   indices.push_back(topB);   indices.push_back(bottomA);
        indices.push_back(topB);   indices.push_back(bottomB); indices.push_back(bottomA);
    };

    // North edge (z = 0)
    for (int x = 0; x < resolution - 1; ++x) {
        unsigned int a = static_cast<unsigned int>(x);
        unsigned int b = static_cast<unsigned int>(x + 1);
        addSkirtSegment(a, b);
    }
    // East edge (x = resolution - 1)
    for (int z = 0; z < resolution - 1; ++z) {
        unsigned int a = static_cast<unsigned int>(z * resolution + (resolution - 1));
        unsigned int b = static_cast<unsigned int>((z + 1) * resolution + (resolution - 1));
        addSkirtSegment(a, b);
    }
    // South edge (z = resolution - 1)
    for (int x = resolution - 1; x > 0; --x) {
        unsigned int a = static_cast<unsigned int>((resolution - 1) * resolution + x);
        unsigned int b = static_cast<unsigned int>((resolution - 1) * resolution + (x - 1));
        addSkirtSegment(a, b);
    }
    // West edge (x = 0)
    for (int z = resolution - 1; z > 0; --z) {
        unsigned int a = static_cast<unsigned int>(z * resolution);
        unsigned int b = static_cast<unsigned int>((z - 1) * resolution);
        addSkirtSegment(a, b);
    }

    auto chunk = std::make_unique<TerrainChunk>();
    chunk->cx = cx;
    chunk->cz = cz;
    chunk->lod = lod;
    chunk->mesh = std::make_unique<Mesh>(vertices, indices);
    chunk->center = Vec3(chunkWorldX + m_settings.chunkSize * 0.5f, 0,
                         chunkWorldZ + m_settings.chunkSize * 0.5f);
    chunk->visible = true;

    m_chunks[chunkKey(cx, cz)] = std::move(chunk);
}

void ChunkedTerrain::update(const Vec3& cameraPos) {
    int radius = static_cast<int>(std::ceil(m_settings.renderDistance / m_settings.chunkSize));
    int camCX = static_cast<int>(std::floor(cameraPos.x / m_settings.chunkSize));
    int camCZ = static_cast<int>(std::floor(cameraPos.z / m_settings.chunkSize));

    // Mark all chunks invisible first, then enable/update visible ones
    for (auto& [key, chunk] : m_chunks) {
        chunk->visible = false;
    }

    int chunksGenerated = 0;
    const int maxChunksPerFrame = std::max(1, m_settings.maxChunkBuildsPerFrame);

    for (int cz = camCZ - radius; cz <= camCZ + radius; cz++) {
        for (int cx = camCX - radius; cx <= camCX + radius; cx++) {
            float worldX = cx * m_settings.chunkSize + m_settings.chunkSize * 0.5f;
            float worldZ = cz * m_settings.chunkSize + m_settings.chunkSize * 0.5f;
            float dist = std::sqrt((worldX - cameraPos.x) * (worldX - cameraPos.x) +
                                   (worldZ - cameraPos.z) * (worldZ - cameraPos.z));

            if (dist > m_settings.renderDistance) continue;

            int desiredLod = computeLOD(dist);
            uint64_t key = chunkKey(cx, cz);

            auto it = m_chunks.find(key);
            if (it == m_chunks.end() || it->second->lod != desiredLod) {
                if (chunksGenerated < maxChunksPerFrame) {
                    generateChunk(cx, cz, desiredLod);
                    chunksGenerated++;
                } else if (it != m_chunks.end()) {
                    // Show stale LOD chunk while we wait for budget
                    it->second->visible = true;
                }
                // If chunk doesn't exist yet and budget exhausted, skip (it'll load next frame)
            }
            if (m_chunks.count(key)) {
                m_chunks[key]->visible = true;
            }
        }
    }

    // Remove chunks far from camera to save memory
    std::vector<uint64_t> toRemove;
    float removeThreshold = m_settings.renderDistance * 1.5f;
    for (auto& [key, chunk] : m_chunks) {
        float dist = std::sqrt((chunk->center.x - cameraPos.x) * (chunk->center.x - cameraPos.x) +
                               (chunk->center.z - cameraPos.z) * (chunk->center.z - cameraPos.z));
        if (dist > removeThreshold) {
            toRemove.push_back(key);
        }
    }
    for (auto key : toRemove) {
        m_chunks.erase(key);
    }
}

void ChunkedTerrain::render(Renderer& renderer, float time) {
    Mat4 identity = Mat4::identity();
    for (auto& [key, chunk] : m_chunks) {
        if (chunk->visible && chunk->mesh) {
            renderer.drawTerrain(*chunk->mesh, identity, time);
        }
    }
}

// ── Frustum-culled render: skip chunks behind / outside the camera ──
static bool isChunkInFrustum(const Vec3& chunkCenter, float chunkHalfSize,
                              float heightScale, const Camera& camera) {
    // Extract frustum planes from VP matrix
    Mat4 vp = camera.getViewProjectionMatrix();
    // Use a cheap sphere test: chunk bounding sphere vs 6 planes
    float radius = std::sqrt(chunkHalfSize * chunkHalfSize * 2.0f + heightScale * heightScale);
    Vec3 c = chunkCenter;

    // Extract 6 frustum planes from the VP matrix columns (Gribb-Hartmann method)
    float planes[6][4];
    // Left
    planes[0][0] = vp.m[3]  + vp.m[0];
    planes[0][1] = vp.m[7]  + vp.m[4];
    planes[0][2] = vp.m[11] + vp.m[8];
    planes[0][3] = vp.m[15] + vp.m[12];
    // Right
    planes[1][0] = vp.m[3]  - vp.m[0];
    planes[1][1] = vp.m[7]  - vp.m[4];
    planes[1][2] = vp.m[11] - vp.m[8];
    planes[1][3] = vp.m[15] - vp.m[12];
    // Bottom
    planes[2][0] = vp.m[3]  + vp.m[1];
    planes[2][1] = vp.m[7]  + vp.m[5];
    planes[2][2] = vp.m[11] + vp.m[9];
    planes[2][3] = vp.m[15] + vp.m[13];
    // Top
    planes[3][0] = vp.m[3]  - vp.m[1];
    planes[3][1] = vp.m[7]  - vp.m[5];
    planes[3][2] = vp.m[11] - vp.m[9];
    planes[3][3] = vp.m[15] - vp.m[13];
    // Near
    planes[4][0] = vp.m[3]  + vp.m[2];
    planes[4][1] = vp.m[7]  + vp.m[6];
    planes[4][2] = vp.m[11] + vp.m[10];
    planes[4][3] = vp.m[15] + vp.m[14];
    // Far
    planes[5][0] = vp.m[3]  - vp.m[2];
    planes[5][1] = vp.m[7]  - vp.m[6];
    planes[5][2] = vp.m[11] - vp.m[10];
    planes[5][3] = vp.m[15] - vp.m[14];

    for (int i = 0; i < 6; i++) {
        float len = std::sqrt(planes[i][0]*planes[i][0] + planes[i][1]*planes[i][1] + planes[i][2]*planes[i][2]);
        if (len < 1e-8f) continue;
        float invLen = 1.0f / len;
        float dist = (planes[i][0]*c.x + planes[i][1]*c.y + planes[i][2]*c.z + planes[i][3]) * invLen;
        if (dist < -radius) return false;
    }
    return true;
}

void ChunkedTerrain::render(Renderer& renderer, const Camera& camera, float time) {
    Mat4 identity = Mat4::identity();
    float halfSize = m_settings.chunkSize * 0.5f;
    for (auto& [key, chunk] : m_chunks) {
        if (chunk->visible && chunk->mesh) {
            if (isChunkInFrustum(chunk->center, halfSize, m_settings.heightScale, camera))
                renderer.drawTerrain(*chunk->mesh, identity, time);
        }
    }
}

void ChunkedTerrain::regenerate() {
    m_chunks.clear();
}

int ChunkedTerrain::getVisibleChunkCount() const {
    int count = 0;
    for (auto& [key, chunk] : m_chunks) {
        if (chunk->visible) count++;
    }
    return count;
}

int ChunkedTerrain::getTotalVertexCount() const {
    int count = 0;
    for (auto& [key, chunk] : m_chunks) {
        if (chunk->visible && chunk->mesh) {
            count += chunk->mesh->getIndexCount() / 3; // approximate
        }
    }
    return count;
}

} // namespace Engine
