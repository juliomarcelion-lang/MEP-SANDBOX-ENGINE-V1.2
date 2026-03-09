#pragma once
#include "math/Vec3.h"
#include <vector>

namespace Engine {

struct Vertex {
    Vec3 position;
    Vec3 normal;
    Vec3 color;

    Vertex() = default;
    Vertex(const Vec3& pos) : position(pos), normal(0, 1, 0), color(1, 1, 1) {}
    Vertex(const Vec3& pos, const Vec3& norm) : position(pos), normal(norm), color(1, 1, 1) {}
    Vertex(const Vec3& pos, const Vec3& norm, const Vec3& col) : position(pos), normal(norm), color(col) {}
};

class Mesh {
public:
    Mesh();
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void setData(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    void draw() const;
    void drawLines() const;

    // Primitive generators
    static Mesh createCube(float size = 1.0f, const Vec3& color = Vec3(1, 1, 1));
    static Mesh createSphere(float radius = 0.5f, int segments = 32, const Vec3& color = Vec3(1, 1, 1));
    static Mesh createCylinder(float radius = 0.5f, float height = 1.0f, int segments = 32, const Vec3& color = Vec3(1, 1, 1));
    static Mesh createCone(float radius = 0.5f, float height = 1.0f, int segments = 32, const Vec3& color = Vec3(1, 1, 1));
    static Mesh createPlane(float size = 10.0f, const Vec3& color = Vec3(0.5f, 0.5f, 0.5f));
    static Mesh createTerrain(int resolution = 128, float size = 100.0f, float heightScale = 8.0f);
    static Mesh createGrid(float size = 10.0f, int divisions = 10);
    static Mesh createArrow(float length = 1.0f, float thickness = 0.02f, const Vec3& color = Vec3(1, 1, 1));

    unsigned int getVAO() const { return m_vao; }
    unsigned int getIndexCount() const { return m_indexCount; }

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    unsigned int m_ebo = 0;
    unsigned int m_indexCount = 0;

    void setupMesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    void cleanup();
};

} // namespace Engine
