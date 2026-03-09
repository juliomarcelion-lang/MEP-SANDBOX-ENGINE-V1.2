#pragma once
#include "math/Vec3.h"
#include "math/Mat4.h"
#include "render/Shader.h"
#include "render/Mesh.h"
#include <memory>

namespace Engine {

class Camera;

class Renderer {
public:
    Renderer();
    ~Renderer();

    void init();
    void beginFrame(const Camera& camera);
    void endFrame();

    void setClearColor(const Vec3& color);
    void setWireframeMode(bool enabled);

    void drawMesh(const Mesh& mesh, const Mat4& transform, const Vec3& color = Vec3(1, 1, 1));
    void drawMeshWireframe(const Mesh& mesh, const Mat4& transform, const Vec3& color = Vec3(1, 1, 1));
    void drawTerrain(const Mesh& mesh, const Mat4& transform, float time);
    void drawGrid();
    void drawLines(const Mesh& mesh, const Mat4& transform);

    // Terrain settings
    void setFogDensity(float d) { m_fogDensity = d; }
    void setFogColor(const Vec3& c) { m_fogColor = c; }
    void setWaterLevel(float w) { m_waterLevel = w; }
    void setSnowLevel(float s) { m_snowLevel = s; }
    void setMaxTerrainHeight(float h) { m_maxTerrainHeight = h; }
    void setLightDir(const Vec3& d) { m_lightDir = d; }

    Shader* getDefaultShader() { return m_defaultShader.get(); }
    Shader* getLineShader() { return m_lineShader.get(); }
    Shader* getTerrainShader() { return m_terrainShader.get(); }

private:
    std::unique_ptr<Shader> m_defaultShader;
    std::unique_ptr<Shader> m_lineShader;
    std::unique_ptr<Shader> m_terrainShader;
    std::unique_ptr<Shader> m_gridShader;
    std::unique_ptr<Mesh> m_gridMesh;

    Mat4 m_viewProjection;
    Vec3 m_cameraPos;
    Vec3 m_clearColor;
    Vec3 m_lightDir;
    Vec3 m_fogColor;
    float m_fogDensity;
    float m_waterLevel;
    float m_snowLevel;
    float m_maxTerrainHeight;
    bool m_wireframe;
};

} // namespace Engine
