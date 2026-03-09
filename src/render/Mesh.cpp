#include "render/Mesh.h"
#include <GL/glew.h>
#include <cmath>

namespace Engine {

constexpr float PI = 3.14159265359f;

Mesh::Mesh() : m_vao(0), m_vbo(0), m_ebo(0), m_indexCount(0) {}

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
    setupMesh(vertices, indices);
}

Mesh::~Mesh() {
    cleanup();
}

Mesh::Mesh(Mesh&& other) noexcept
    : m_vao(other.m_vao), m_vbo(other.m_vbo), m_ebo(other.m_ebo), m_indexCount(other.m_indexCount) {
    other.m_vao = other.m_vbo = other.m_ebo = 0;
    other.m_indexCount = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        cleanup();
        m_vao = other.m_vao;
        m_vbo = other.m_vbo;
        m_ebo = other.m_ebo;
        m_indexCount = other.m_indexCount;
        other.m_vao = other.m_vbo = other.m_ebo = 0;
        other.m_indexCount = 0;
    }
    return *this;
}

void Mesh::setData(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
    cleanup();
    setupMesh(vertices, indices);
}

void Mesh::draw() const {
    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Mesh::drawLines() const {
    glBindVertexArray(m_vao);
    glDrawElements(GL_LINES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Mesh::setupMesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
    m_indexCount = static_cast<unsigned int>(indices.size());

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);

    glBindVertexArray(m_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Position attribute
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

    // Normal attribute
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    // Color attribute
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));

    glBindVertexArray(0);
}

void Mesh::cleanup() {
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_ebo) glDeleteBuffers(1, &m_ebo);
    m_vao = m_vbo = m_ebo = 0;
    m_indexCount = 0;
}

Mesh Mesh::createCube(float size, const Vec3& color) {
    float h = size / 2.0f;
    std::vector<Vertex> vertices = {
        // Front face
        {{-h, -h,  h}, {0, 0, 1}, color}, {{h, -h,  h}, {0, 0, 1}, color},
        {{h,  h,  h}, {0, 0, 1}, color}, {{-h,  h,  h}, {0, 0, 1}, color},
        // Back face
        {{h, -h, -h}, {0, 0, -1}, color}, {{-h, -h, -h}, {0, 0, -1}, color},
        {{-h,  h, -h}, {0, 0, -1}, color}, {{h,  h, -h}, {0, 0, -1}, color},
        // Top face
        {{-h,  h,  h}, {0, 1, 0}, color}, {{h,  h,  h}, {0, 1, 0}, color},
        {{h,  h, -h}, {0, 1, 0}, color}, {{-h,  h, -h}, {0, 1, 0}, color},
        // Bottom face
        {{-h, -h, -h}, {0, -1, 0}, color}, {{h, -h, -h}, {0, -1, 0}, color},
        {{h, -h,  h}, {0, -1, 0}, color}, {{-h, -h,  h}, {0, -1, 0}, color},
        // Right face
        {{h, -h,  h}, {1, 0, 0}, color}, {{h, -h, -h}, {1, 0, 0}, color},
        {{h,  h, -h}, {1, 0, 0}, color}, {{h,  h,  h}, {1, 0, 0}, color},
        // Left face
        {{-h, -h, -h}, {-1, 0, 0}, color}, {{-h, -h,  h}, {-1, 0, 0}, color},
        {{-h,  h,  h}, {-1, 0, 0}, color}, {{-h,  h, -h}, {-1, 0, 0}, color},
    };

    std::vector<unsigned int> indices = {
        0, 1, 2, 2, 3, 0,       // Front
        4, 5, 6, 6, 7, 4,       // Back
        8, 9, 10, 10, 11, 8,    // Top
        12, 13, 14, 14, 15, 12, // Bottom
        16, 17, 18, 18, 19, 16, // Right
        20, 21, 22, 22, 23, 20  // Left
    };

    return Mesh(vertices, indices);
}

Mesh Mesh::createSphere(float radius, int segments, const Vec3& color) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    for (int y = 0; y <= segments; y++) {
        for (int x = 0; x <= segments; x++) {
            float xSegment = static_cast<float>(x) / segments;
            float ySegment = static_cast<float>(y) / segments;
            float xPos = std::cos(xSegment * 2.0f * PI) * std::sin(ySegment * PI);
            float yPos = std::cos(ySegment * PI);
            float zPos = std::sin(xSegment * 2.0f * PI) * std::sin(ySegment * PI);

            Vec3 pos(xPos * radius, yPos * radius, zPos * radius);
            Vec3 norm(xPos, yPos, zPos);
            vertices.push_back({pos, norm, color});
        }
    }

    for (int y = 0; y < segments; y++) {
        for (int x = 0; x < segments; x++) {
            unsigned int i0 = y * (segments + 1) + x;
            unsigned int i1 = i0 + 1;
            unsigned int i2 = i0 + segments + 1;
            unsigned int i3 = i2 + 1;

            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);
            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }

    return Mesh(vertices, indices);
}

Mesh Mesh::createCylinder(float radius, float height, int segments, const Vec3& color) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    float halfHeight = height / 2.0f;

    // Side vertices
    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * PI;
        float x = std::cos(angle) * radius;
        float z = std::sin(angle) * radius;
        Vec3 norm(std::cos(angle), 0, std::sin(angle));

        vertices.push_back({{x, -halfHeight, z}, norm, color});
        vertices.push_back({{x, halfHeight, z}, norm, color});
    }

    // Side indices
    for (int i = 0; i < segments; i++) {
        unsigned int base = i * 2;
        indices.push_back(base);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
        indices.push_back(base + 1);
        indices.push_back(base + 3);
        indices.push_back(base + 2);
    }

    // Top cap
    unsigned int topCenter = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{0, halfHeight, 0}, {0, 1, 0}, color});
    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * PI;
        float x = std::cos(angle) * radius;
        float z = std::sin(angle) * radius;
        vertices.push_back({{x, halfHeight, z}, {0, 1, 0}, color});
    }
    for (int i = 0; i < segments; i++) {
        indices.push_back(topCenter);
        indices.push_back(topCenter + i + 2);
        indices.push_back(topCenter + i + 1);
    }

    // Bottom cap
    unsigned int bottomCenter = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{0, -halfHeight, 0}, {0, -1, 0}, color});
    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * PI;
        float x = std::cos(angle) * radius;
        float z = std::sin(angle) * radius;
        vertices.push_back({{x, -halfHeight, z}, {0, -1, 0}, color});
    }
    for (int i = 0; i < segments; i++) {
        indices.push_back(bottomCenter);
        indices.push_back(bottomCenter + i + 1);
        indices.push_back(bottomCenter + i + 2);
    }

    return Mesh(vertices, indices);
}

Mesh Mesh::createCone(float radius, float height, int segments, const Vec3& color) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    float halfHeight = height / 2.0f;

    // Tip vertex
    unsigned int tipIndex = 0;
    vertices.push_back({{0, halfHeight, 0}, {0, 1, 0}, color});

    // Base vertices
    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * PI;
        float x = std::cos(angle) * radius;
        float z = std::sin(angle) * radius;
        
        Vec3 side(x, 0, z);
        side.normalize();
        Vec3 up(0, radius / height, 0);
        Vec3 norm = (side + up).normalized();
        
        vertices.push_back({{x, -halfHeight, z}, norm, color});
    }

    // Side triangles
    for (int i = 0; i < segments; i++) {
        indices.push_back(tipIndex);
        indices.push_back(i + 1);
        indices.push_back(i + 2);
    }

    // Base cap
    unsigned int baseCenter = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{0, -halfHeight, 0}, {0, -1, 0}, color});
    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * PI;
        float x = std::cos(angle) * radius;
        float z = std::sin(angle) * radius;
        vertices.push_back({{x, -halfHeight, z}, {0, -1, 0}, color});
    }
    for (int i = 0; i < segments; i++) {
        indices.push_back(baseCenter);
        indices.push_back(baseCenter + i + 1);
        indices.push_back(baseCenter + i + 2);
    }

    return Mesh(vertices, indices);
}

Mesh Mesh::createPlane(float size, const Vec3& color) {
    float h = size / 2.0f;
    std::vector<Vertex> vertices = {
        {{-h, 0, -h}, {0, 1, 0}, color},
        {{h, 0, -h}, {0, 1, 0}, color},
        {{h, 0, h}, {0, 1, 0}, color},
        {{-h, 0, h}, {0, 1, 0}, color},
    };
    std::vector<unsigned int> indices = {0, 2, 1, 0, 3, 2};
    return Mesh(vertices, indices);
}

Mesh Mesh::createTerrain(int resolution, float size, float heightScale) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    if (resolution < 2) resolution = 2;
    vertices.reserve(static_cast<size_t>(resolution) * static_cast<size_t>(resolution));
    indices.reserve(static_cast<size_t>((resolution - 1)) * static_cast<size_t>((resolution - 1)) * 6);

    const float half = size * 0.5f;
    const float step = size / static_cast<float>(resolution - 1);

    // Better multi-octave noise for terrain
    auto noiseHash = [](float x, float z) -> float {
        float n = std::sin(x * 127.1f + z * 311.7f) * 43758.5453f;
        return n - std::floor(n);
    };

    auto smoothNoise = [&](float x, float z) -> float {
        float ix = std::floor(x), iz = std::floor(z);
        float fx = x - ix, fz = z - iz;
        fx = fx * fx * (3.0f - 2.0f * fx);
        fz = fz * fz * (3.0f - 2.0f * fz);
        float a = noiseHash(ix, iz);
        float b = noiseHash(ix + 1, iz);
        float c = noiseHash(ix, iz + 1);
        float d = noiseHash(ix + 1, iz + 1);
        return a + (b - a) * fx + (c - a) * fz + (a - b - c + d) * fx * fz;
    };

    auto fbm = [&](float x, float z, int octaves) -> float {
        float value = 0.0f, amp = 1.0f, freq = 1.0f, maxVal = 0.0f;
        for (int i = 0; i < octaves; i++) {
            value += amp * smoothNoise(x * freq, z * freq);
            maxVal += amp;
            amp *= 0.45f;
            freq *= 2.1f;
        }
        return value / maxVal;
    };

    auto getHeight = [&](float x, float z) -> float {
        float continental = fbm(x * 0.008f, z * 0.008f, 6);
        float detail = fbm(x * 0.03f + 50.0f, z * 0.03f + 50.0f, 4);
        float ridged = 1.0f - std::abs(fbm(x * 0.015f + 100.0f, z * 0.015f + 100.0f, 5) * 2.0f - 1.0f);
        ridged = ridged * ridged;

        float h = (continental * 0.55f + detail * 0.20f + ridged * 0.25f);
        h = h * 2.0f - 1.0f; // center around 0
        return h * heightScale;
    };

    for (int z = 0; z < resolution; z++) {
        for (int x = 0; x < resolution; x++) {
            const float px = -half + x * step;
            const float pz = -half + z * step;
            const float h = getHeight(px, pz);

            const float hL = getHeight(px - step, pz);
            const float hR = getHeight(px + step, pz);
            const float hD = getHeight(px, pz - step);
            const float hU = getHeight(px, pz + step);
            Vec3 normal = Vec3(hL - hR, 2.0f * step, hD - hU).normalized();

            // Just white - the terrain shader handles coloring
            Vec3 color(1.0f, 1.0f, 1.0f);

            vertices.push_back({Vec3(px, h, pz), normal, color});
        }
    }

    for (int z = 0; z < resolution - 1; z++) {
        for (int x = 0; x < resolution - 1; x++) {
            const unsigned int i0 = static_cast<unsigned int>(z * resolution + x);
            const unsigned int i1 = i0 + 1;
            const unsigned int i2 = i0 + static_cast<unsigned int>(resolution);
            const unsigned int i3 = i2 + 1;

            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);

            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }

    return Mesh(vertices, indices);
}

Mesh Mesh::createGrid(float size, int divisions) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    float step = size / divisions;
    float half = size / 2.0f;

    Vec3 gridColor(0.4f, 0.4f, 0.4f);
    Vec3 axisColorX(0.8f, 0.2f, 0.2f);
    Vec3 axisColorZ(0.2f, 0.2f, 0.8f);

    unsigned int idx = 0;
    for (int i = 0; i <= divisions; i++) {
        float pos = -half + i * step;
        Vec3 color = (i == divisions / 2) ? axisColorX : gridColor;
        
        // Lines parallel to X axis
        vertices.push_back({{-half, 0, pos}, {0, 1, 0}, color});
        vertices.push_back({{half, 0, pos}, {0, 1, 0}, color});
        indices.push_back(idx++);
        indices.push_back(idx++);

        // Lines parallel to Z axis
        color = (i == divisions / 2) ? axisColorZ : gridColor;
        vertices.push_back({{pos, 0, -half}, {0, 1, 0}, color});
        vertices.push_back({{pos, 0, half}, {0, 1, 0}, color});
        indices.push_back(idx++);
        indices.push_back(idx++);
    }

    return Mesh(vertices, indices);
}

Mesh Mesh::createArrow(float length, float thickness, const Vec3& color) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    float shaftLength = length * 0.7f;
    float headLength = length * 0.3f;
    float headRadius = thickness * 3.0f;
    int segments = 16;

    // Shaft (cylinder along Y axis)
    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * PI;
        float x = std::cos(angle) * thickness;
        float z = std::sin(angle) * thickness;
        Vec3 norm(std::cos(angle), 0, std::sin(angle));

        vertices.push_back({{x, 0, z}, norm, color});
        vertices.push_back({{x, shaftLength, z}, norm, color});
    }

    for (int i = 0; i < segments; i++) {
        unsigned int base = i * 2;
        indices.push_back(base);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
        indices.push_back(base + 1);
        indices.push_back(base + 3);
        indices.push_back(base + 2);
    }

    // Arrowhead (cone)
    unsigned int tipIndex = static_cast<unsigned int>(vertices.size());
    vertices.push_back({{0, length, 0}, {0, 1, 0}, color});

    for (int i = 0; i <= segments; i++) {
        float angle = static_cast<float>(i) / segments * 2.0f * PI;
        float x = std::cos(angle) * headRadius;
        float z = std::sin(angle) * headRadius;
        Vec3 norm(std::cos(angle), headRadius / headLength, std::sin(angle));
        norm.normalize();
        vertices.push_back({{x, shaftLength, z}, norm, color});
    }

    for (int i = 0; i < segments; i++) {
        indices.push_back(tipIndex);
        indices.push_back(tipIndex + i + 1);
        indices.push_back(tipIndex + i + 2);
    }

    return Mesh(vertices, indices);
}

} // namespace Engine
