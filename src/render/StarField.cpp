#include "render/StarField.h"
#include "render/Camera.h"
#include <GL/glew.h>
#include <cstdlib>
#include <cmath>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Engine {

StarField::StarField() {}
StarField::~StarField() { shutdown(); }

void StarField::init(unsigned int starCount) {
    m_starCount = starCount;

    m_shader = std::make_unique<Shader>("shaders/stars.vert", "shaders/stars.frag");

    // Generate random stars on a unit sphere (radius ~400)
    // Each vertex: x,y,z (position), size (float), brightness (float)
    std::vector<float> data;
    data.reserve(starCount * 5);

    // Use a fixed seed for reproducible stars
    unsigned int seed = 12345;
    auto rng = [&]() -> float {
        seed = seed * 1664525u + 1013904223u;
        return (float)(seed & 0xFFFFFF) / (float)0xFFFFFF;
    };

    float radius = 400.0f;

    for (unsigned int i = 0; i < starCount; i++) {
        // Uniform distribution on sphere surface
        float theta = 2.0f * (float)M_PI * rng();
        float phi   = acos(1.0f - 2.0f * rng());

        float x = radius * sin(phi) * cos(theta);
        float y = radius * sin(phi) * sin(theta);
        float z = radius * cos(phi);

        // Size: most stars are tiny (1.0), a few are bigger (up to 3.0)
        float r = rng();
        float size = (r < 0.85f) ? 1.0f : (r < 0.95f ? 2.0f : 3.0f);

        // Brightness: vary between 0.4 and 1.0
        float brightness = 0.4f + rng() * 0.6f;

        data.push_back(x);
        data.push_back(y);
        data.push_back(z);
        data.push_back(size);
        data.push_back(brightness);
    }

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);

    // Position (3 floats)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    // Size (1 float)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    // Brightness (1 float)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(4 * sizeof(float)));

    glBindVertexArray(0);
}

void StarField::render(const Camera& camera) {
    if (!m_vao) return;

    m_shader->use();

    // Strip translation from view matrix so stars stay "at infinity"
    Mat4 view = camera.getViewMatrix();
    // Zero out translation column
    view.m[12] = 0.0f;
    view.m[13] = 0.0f;
    view.m[14] = 0.0f;

    m_shader->setMat4("u_View", view);
    m_shader->setMat4("u_Projection", camera.getProjectionMatrix());

    // Enable additive blending for stars against the black background
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glEnable(GL_PROGRAM_POINT_SIZE);

    glBindVertexArray(m_vao);
    glDrawArrays(GL_POINTS, 0, (GLsizei)m_starCount);
    glBindVertexArray(0);

    glDisable(GL_PROGRAM_POINT_SIZE);
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_BLEND);
}

void StarField::shutdown() {
    if (m_vbo) { glDeleteBuffers(1, &m_vbo); m_vbo = 0; }
    if (m_vao) { glDeleteVertexArrays(1, &m_vao); m_vao = 0; }
}

} // namespace Engine
