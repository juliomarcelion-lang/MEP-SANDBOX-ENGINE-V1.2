#include "gizmo/AxisRenderer.h"
#include "render/Camera.h"
#include <GL/glew.h>
#include <cmath>

namespace Engine {

constexpr float PI = 3.14159265359f;

AxisRenderer::AxisRenderer() {}

AxisRenderer::~AxisRenderer() {}

void AxisRenderer::init() {
    m_shader = std::make_unique<Shader>("shaders/gizmo.vert", "shaders/gizmo.frag");
    createAxisMeshes();
}

void AxisRenderer::createAxisMeshes() {
    // Colors
    Vec3 red(1.0f, 0.2f, 0.2f);
    Vec3 green(0.2f, 1.0f, 0.2f);
    Vec3 blue(0.2f, 0.4f, 1.0f);

    float axisLength = 1.0f;
    float axisThickness = 0.015f;
    int segments = 12;

    // Create cylinder meshes for each axis
    auto createAxisCylinder = [&](const Vec3& color, int axis) -> std::unique_ptr<Mesh> {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        for (int i = 0; i <= segments; i++) {
            float angle = static_cast<float>(i) / segments * 2.0f * PI;
            float u = std::cos(angle) * axisThickness;
            float v = std::sin(angle) * axisThickness;
            
            Vec3 p0, p1, norm;
            if (axis == 0) { // X axis
                p0 = Vec3(0, u, v);
                p1 = Vec3(axisLength * 0.8f, u, v);
                norm = Vec3(0, std::cos(angle), std::sin(angle));
            } else if (axis == 1) { // Y axis
                p0 = Vec3(u, 0, v);
                p1 = Vec3(u, axisLength * 0.8f, v);
                norm = Vec3(std::cos(angle), 0, std::sin(angle));
            } else { // Z axis
                p0 = Vec3(u, v, 0);
                p1 = Vec3(u, v, axisLength * 0.8f);
                norm = Vec3(std::cos(angle), std::sin(angle), 0);
            }

            vertices.push_back({p0, norm, color});
            vertices.push_back({p1, norm, color});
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

        return std::make_unique<Mesh>(vertices, indices);
    };

    auto createArrowHead = [&](const Vec3& color, int axis) -> std::unique_ptr<Mesh> {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        float coneRadius = axisThickness * 3.0f;
        float coneHeight = axisLength * 0.2f;
        float basePos = axisLength * 0.8f;

        // Tip vertex
        Vec3 tip;
        if (axis == 0) tip = Vec3(axisLength, 0, 0);
        else if (axis == 1) tip = Vec3(0, axisLength, 0);
        else tip = Vec3(0, 0, axisLength);

        vertices.push_back({tip, tip.normalized(), color});

        for (int i = 0; i <= segments; i++) {
            float angle = static_cast<float>(i) / segments * 2.0f * PI;
            float u = std::cos(angle) * coneRadius;
            float v = std::sin(angle) * coneRadius;

            Vec3 p, norm;
            if (axis == 0) {
                p = Vec3(basePos, u, v);
                norm = Vec3(coneRadius / coneHeight, std::cos(angle), std::sin(angle)).normalized();
            } else if (axis == 1) {
                p = Vec3(u, basePos, v);
                norm = Vec3(std::cos(angle), coneRadius / coneHeight, std::sin(angle)).normalized();
            } else {
                p = Vec3(u, v, basePos);
                norm = Vec3(std::cos(angle), std::sin(angle), coneRadius / coneHeight).normalized();
            }

            vertices.push_back({p, norm, color});
        }

        for (int i = 0; i < segments; i++) {
            indices.push_back(0);
            indices.push_back(i + 1);
            indices.push_back(i + 2);
        }

        return std::make_unique<Mesh>(vertices, indices);
    };

    m_xAxis = createAxisCylinder(red, 0);
    m_yAxis = createAxisCylinder(green, 1);
    m_zAxis = createAxisCylinder(blue, 2);
    m_xArrowHead = createArrowHead(red, 0);
    m_yArrowHead = createArrowHead(green, 1);
    m_zArrowHead = createArrowHead(blue, 2);
}

void AxisRenderer::render(const Camera& camera, const Vec3& position, float scale) {
    glDisable(GL_DEPTH_TEST);
    
    m_shader->use();
    m_shader->setMat4("u_ViewProjection", camera.getViewProjectionMatrix());
    
    Mat4 model = Mat4::translate(position) * Mat4::scale(Vec3(scale, scale, scale));
    m_shader->setMat4("u_Model", model);

    m_xAxis->draw();
    m_yAxis->draw();
    m_zAxis->draw();
    m_xArrowHead->draw();
    m_yArrowHead->draw();
    m_zArrowHead->draw();

    glEnable(GL_DEPTH_TEST);
}

void AxisRenderer::renderScreenAxis(const Camera& camera, int screenWidth, int screenHeight) {
    // Render a small axis indicator in the corner of the screen
    glViewport(screenWidth - 100, 10, 90, 90);
    glDisable(GL_DEPTH_TEST);

    // Create a view matrix that only contains rotation (no translation)
    Mat4 view = camera.getViewMatrix();
    view.m[12] = view.m[13] = view.m[14] = 0; // Remove translation
    
    // Fixed orthographic projection for screen corner
    Mat4 proj = Mat4::orthographic(-2, 2, -2, 2, -10, 10);
    
    m_shader->use();
    m_shader->setMat4("u_ViewProjection", proj * view);
    m_shader->setMat4("u_Model", Mat4::identity());

    m_xAxis->draw();
    m_yAxis->draw();
    m_zAxis->draw();
    m_xArrowHead->draw();
    m_yArrowHead->draw();
    m_zArrowHead->draw();

    // Restore viewport
    glViewport(0, 0, screenWidth, screenHeight);
    glEnable(GL_DEPTH_TEST);
}

} // namespace Engine
