#include "render/GlobeRenderer.h"
#include <GL/glew.h>
#include <cmath>
#include <vector>
#include <stdexcept>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Engine {

GlobeRenderer::GlobeRenderer()  = default;
GlobeRenderer::~GlobeRenderer() { shutdown(); }

void GlobeRenderer::init(int seed, int stacks, int slices) {
    m_seed   = seed;
    m_shader = std::make_unique<Shader>("shaders/globe.vert", "shaders/globe.frag");
    buildSphereMesh(std::max(24, stacks), std::max(24, slices));
}

void GlobeRenderer::setSeed(int seed) {
    m_seed = seed;
}

void GlobeRenderer::buildSphereMesh(int stacks, int slices) {
    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;
    verts.reserve((size_t)(stacks + 1) * (slices + 1));

    for (int i = 0; i <= stacks; i++) {
        float phi  = (float)M_PI * i / stacks;          // 0 .. pi
        float sinP = std::sin(phi);
        float cosP = std::cos(phi);

        for (int j = 0; j <= slices; j++) {
            float theta = 2.0f * (float)M_PI * j / slices;  // 0 .. 2pi
            float x = sinP * std::cos(theta);
            float y = cosP;
            float z = sinP * std::sin(theta);

            Vertex v;
            v.position = Vec3(x, y, z);   // unit sphere
            v.normal   = Vec3(x, y, z);   // outward normal = position on unit sphere
            v.color    = Vec3(1, 1, 1);   // unused (shader handles color)
            verts.push_back(v);
        }
    }

    for (int i = 0; i < stacks; i++) {
        for (int j = 0; j < slices; j++) {
            unsigned int a = (unsigned int)(i       * (slices + 1) + j);
            unsigned int b = (unsigned int)((i + 1) * (slices + 1) + j);
            unsigned int c = (unsigned int)((i + 1) * (slices + 1) + j + 1);
            unsigned int d = (unsigned int)(i       * (slices + 1) + j + 1);
            idx.push_back(a); idx.push_back(b); idx.push_back(c);
            idx.push_back(a); idx.push_back(c); idx.push_back(d);
        }
    }

    m_mesh = std::make_unique<Mesh>(verts, idx);
}

void GlobeRenderer::render(const Camera& camera, const Mat4& modelMatrix,
                            const Vec3& lightDir, float waterLevel, float snowLevel) {
    if (!m_shader || !m_mesh) return;

    m_shader->use();
    m_shader->setMat4("u_Model",           modelMatrix);
    m_shader->setMat4("u_ViewProjection",  camera.getViewProjectionMatrix());
    m_shader->setVec3("u_LightDir",        lightDir);
    m_shader->setInt ("u_Seed",            m_seed);
    m_shader->setFloat("u_HeightScale",    heightScale);
    m_shader->setFloat("u_WaterLevel",     waterLevel);
    m_shader->setFloat("u_SnowLevel",      snowLevel);

    m_mesh->draw();
}

void GlobeRenderer::shutdown() {
    m_shader.reset();
    m_mesh.reset();
}

} // namespace Engine
