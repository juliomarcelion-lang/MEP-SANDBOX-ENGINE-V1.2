#pragma once
#include "render/Shader.h"
#include "render/Mesh.h"
#include "render/Camera.h"
#include "math/Vec3.h"
#include "math/Mat4.h"
#include <memory>

namespace Engine {

// Renders a procedurally-displaced sphere as a planet globe.
// Displacement and biome colouring are done in the vertex/fragment shaders.
class GlobeRenderer {
public:
    GlobeRenderer();
    ~GlobeRenderer();

    void init(int seed = 42, int stacks = 128, int slices = 128);
    void render(const Camera& camera, const Mat4& modelMatrix,
                const Vec3& lightDir, float waterLevel, float snowLevel);
    void shutdown();

    void setSeed(int seed);
    float heightScale = 0.18f;   // fraction of radius for max displacement

private:
    std::unique_ptr<Shader> m_shader;
    std::unique_ptr<Mesh>   m_mesh;
    int   m_seed  = 42;

    // Build a high-res UV sphere
    void buildSphereMesh(int stacks, int slices);
};

} // namespace Engine
