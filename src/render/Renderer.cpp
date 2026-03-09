#include "render/Renderer.h"
#include "render/Camera.h"
#include <GL/glew.h>

namespace Engine {

Renderer::Renderer()
    : m_clearColor(0.52f, 0.63f, 0.75f)
    , m_wireframe(false)
    , m_lightDir(0.4f, 0.85f, 0.35f)
    , m_fogColor(0.62f, 0.70f, 0.80f)
    , m_fogDensity(0.8f)
    , m_waterLevel(-1.0f)
    , m_snowLevel(18.0f)
    , m_maxTerrainHeight(12.0f)
{}

Renderer::~Renderer() {}

void Renderer::init() {
    m_defaultShader = std::make_unique<Shader>("shaders/default.vert", "shaders/default.frag");
    m_lineShader = std::make_unique<Shader>("shaders/line.vert", "shaders/line.frag");
    m_terrainShader = std::make_unique<Shader>("shaders/terrain.vert", "shaders/terrain.frag");
    m_gridShader = std::make_unique<Shader>("shaders/grid2.vert", "shaders/grid2.frag");

    // Simple quad for the infinite grid shader
    std::vector<Vertex> gridVerts = {
        {{-1, 0, -1}, {0,1,0}, {1,1,1}},
        {{ 1, 0, -1}, {0,1,0}, {1,1,1}},
        {{ 1, 0,  1}, {0,1,0}, {1,1,1}},
        {{-1, 0,  1}, {0,1,0}, {1,1,1}},
    };
    std::vector<unsigned int> gridIdx = {0,2,1, 0,3,2};
    m_gridMesh = std::make_unique<Mesh>(Mesh(gridVerts, gridIdx));
}

void Renderer::beginFrame(const Camera& camera) {
    glClearColor(m_clearColor.x, m_clearColor.y, m_clearColor.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_viewProjection = camera.getViewProjectionMatrix();
    m_cameraPos = camera.getPosition();
}

void Renderer::endFrame() {
    // Nothing special for now
}

void Renderer::setClearColor(const Vec3& color) {
    m_clearColor = color;
}

void Renderer::setWireframeMode(bool enabled) {
    m_wireframe = enabled;
    glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
}

void Renderer::drawMesh(const Mesh& mesh, const Mat4& transform, const Vec3& color) {
    m_defaultShader->use();
    m_defaultShader->setMat4("u_ViewProjection", m_viewProjection);
    m_defaultShader->setMat4("u_Model", transform);
    m_defaultShader->setVec3("u_Color", color);
    m_defaultShader->setFloat("u_UseVertexColor", 0.0f);
    m_defaultShader->setVec3("u_ViewPos", m_cameraPos);
    m_defaultShader->setVec3("u_LightDir", m_lightDir);
    mesh.draw();
}

void Renderer::drawMeshWireframe(const Mesh& mesh, const Mat4& transform, const Vec3& color) {
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    drawMesh(mesh, transform, color);
    glPolygonMode(GL_FRONT_AND_BACK, m_wireframe ? GL_LINE : GL_FILL);
}

void Renderer::drawTerrain(const Mesh& mesh, const Mat4& transform, float time) {
    m_terrainShader->use();
    m_terrainShader->setMat4("u_ViewProjection", m_viewProjection);
    m_terrainShader->setMat4("u_Model", transform);
    m_terrainShader->setVec3("u_ViewPos", m_cameraPos);
    m_terrainShader->setVec3("u_LightDir", m_lightDir);
    m_terrainShader->setFloat("u_Time", time);
    m_terrainShader->setFloat("u_WaterLevel", m_waterLevel);
    m_terrainShader->setFloat("u_SnowLevel", m_snowLevel);
    m_terrainShader->setFloat("u_MaxHeight", m_maxTerrainHeight);
    m_terrainShader->setVec3("u_FogColor", m_fogColor);
    m_terrainShader->setFloat("u_FogDensity", m_fogDensity);
    mesh.draw();
}

void Renderer::drawGrid() {
    m_gridShader->use();
    m_gridShader->setMat4("u_ViewProjection", m_viewProjection);
    m_gridShader->setVec3("u_CameraPos", m_cameraPos);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    m_gridMesh->draw();
    glDepthMask(GL_TRUE);
}

void Renderer::drawLines(const Mesh& mesh, const Mat4& transform) {
    m_lineShader->use();
    m_lineShader->setMat4("u_ViewProjection", m_viewProjection);
    m_lineShader->setMat4("u_Model", transform);
    mesh.drawLines();
}

} // namespace Engine
