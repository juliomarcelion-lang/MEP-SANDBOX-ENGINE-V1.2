#include "gizmo/Gizmo.h"
#include "render/Camera.h"
#include "scene/SceneObject.h"
#include <GL/glew.h>
#include <cmath>
#include <algorithm>

namespace Engine {

constexpr float PI = 3.14159265359f;

Gizmo::Gizmo()
    : m_target(nullptr)
    , m_mode(GizmoMode::Translate)
    , m_activeAxis(GizmoAxis::None)
    , m_hoveredAxis(GizmoAxis::None)
    , m_size(1.0f)
    , m_isDragging(false)
{}

Gizmo::~Gizmo() {}

void Gizmo::init() {
    m_shader = std::make_unique<Shader>("shaders/gizmo.vert", "shaders/gizmo.frag");
    createTranslateMeshes();
    createScaleMeshes();
    createRotateMeshes();
}

Vec3 Gizmo::getGizmoColor(GizmoAxis axis, bool hovered) {
    float intensity = hovered ? 1.0f : 0.8f;
    switch (axis) {
        case GizmoAxis::X: return Vec3(1.0f, 0.2f, 0.2f) * intensity;
        case GizmoAxis::Y: return Vec3(0.2f, 1.0f, 0.2f) * intensity;
        case GizmoAxis::Z: return Vec3(0.2f, 0.4f, 1.0f) * intensity;
        case GizmoAxis::XY: return Vec3(0.8f, 0.8f, 0.2f) * intensity;
        case GizmoAxis::XZ: return Vec3(0.8f, 0.4f, 0.8f) * intensity;
        case GizmoAxis::YZ: return Vec3(0.2f, 0.8f, 0.8f) * intensity;
        case GizmoAxis::All: return Vec3(1.0f, 1.0f, 1.0f) * intensity;
        default: return Vec3(0.5f, 0.5f, 0.5f);
    }
}

void Gizmo::createTranslateMeshes() {
    int segments = 16;
    float thickness = 0.02f;
    float length = 1.0f;
    float arrowSize = 0.15f;
    float planeSize = 0.25f;

    auto createAxisLine = [&](int axis, const Vec3& color) -> std::unique_ptr<Mesh> {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        for (int i = 0; i <= segments; i++) {
            float angle = static_cast<float>(i) / segments * 2.0f * PI;
            float u = std::cos(angle) * thickness;
            float v = std::sin(angle) * thickness;
            Vec3 p0, p1, norm;
            
            if (axis == 0) { p0 = Vec3(0, u, v); p1 = Vec3(length - arrowSize, u, v); norm = Vec3(0, std::cos(angle), std::sin(angle)); }
            else if (axis == 1) { p0 = Vec3(u, 0, v); p1 = Vec3(u, length - arrowSize, v); norm = Vec3(std::cos(angle), 0, std::sin(angle)); }
            else { p0 = Vec3(u, v, 0); p1 = Vec3(u, v, length - arrowSize); norm = Vec3(std::cos(angle), std::sin(angle), 0); }

            vertices.push_back({p0, norm, color});
            vertices.push_back({p1, norm, color});
        }

        for (int i = 0; i < segments; i++) {
            unsigned int base = i * 2;
            indices.push_back(base); indices.push_back(base + 1); indices.push_back(base + 2);
            indices.push_back(base + 1); indices.push_back(base + 3); indices.push_back(base + 2);
        }
        return std::make_unique<Mesh>(vertices, indices);
    };

    auto createArrow = [&](int axis, const Vec3& color) -> std::unique_ptr<Mesh> {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        float coneRadius = thickness * 4.0f;

        Vec3 tip;
        if (axis == 0) tip = Vec3(length, 0, 0);
        else if (axis == 1) tip = Vec3(0, length, 0);
        else tip = Vec3(0, 0, length);

        vertices.push_back({tip, tip.normalized(), color});

        for (int i = 0; i <= segments; i++) {
            float angle = static_cast<float>(i) / segments * 2.0f * PI;
            float u = std::cos(angle) * coneRadius;
            float v = std::sin(angle) * coneRadius;
            Vec3 p, norm;
            float basePos = length - arrowSize;

            if (axis == 0) { p = Vec3(basePos, u, v); norm = Vec3(0.5f, std::cos(angle), std::sin(angle)).normalized(); }
            else if (axis == 1) { p = Vec3(u, basePos, v); norm = Vec3(std::cos(angle), 0.5f, std::sin(angle)).normalized(); }
            else { p = Vec3(u, v, basePos); norm = Vec3(std::cos(angle), std::sin(angle), 0.5f).normalized(); }

            vertices.push_back({p, norm, color});
        }

        for (int i = 0; i < segments; i++) {
            indices.push_back(0);
            indices.push_back(i + 1);
            indices.push_back(i + 2);
        }
        return std::make_unique<Mesh>(vertices, indices);
    };

    auto createPlane = [&](int axis1, int axis2, const Vec3& color) -> std::unique_ptr<Mesh> {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        float offset = 0.3f;

        Vec3 p[4];
        Vec3 norm;
        if (axis1 == 0 && axis2 == 1) { // XY
            p[0] = Vec3(offset, offset, 0); p[1] = Vec3(offset + planeSize, offset, 0);
            p[2] = Vec3(offset + planeSize, offset + planeSize, 0); p[3] = Vec3(offset, offset + planeSize, 0);
            norm = Vec3(0, 0, 1);
        } else if (axis1 == 0 && axis2 == 2) { // XZ
            p[0] = Vec3(offset, 0, offset); p[1] = Vec3(offset + planeSize, 0, offset);
            p[2] = Vec3(offset + planeSize, 0, offset + planeSize); p[3] = Vec3(offset, 0, offset + planeSize);
            norm = Vec3(0, 1, 0);
        } else { // YZ
            p[0] = Vec3(0, offset, offset); p[1] = Vec3(0, offset + planeSize, offset);
            p[2] = Vec3(0, offset + planeSize, offset + planeSize); p[3] = Vec3(0, offset, offset + planeSize);
            norm = Vec3(1, 0, 0);
        }

        for (int i = 0; i < 4; i++) vertices.push_back({p[i], norm, color});
        indices = {0, 1, 2, 0, 2, 3};
        return std::make_unique<Mesh>(vertices, indices);
    };

    Vec3 red(1.0f, 0.2f, 0.2f), green(0.2f, 1.0f, 0.2f), blue(0.2f, 0.4f, 1.0f);
    Vec3 yellow(0.9f, 0.9f, 0.3f), purple(0.9f, 0.4f, 0.9f), cyan(0.3f, 0.9f, 0.9f);

    m_translateX = createAxisLine(0, red);
    m_translateY = createAxisLine(1, green);
    m_translateZ = createAxisLine(2, blue);
    m_translateXArrow = createArrow(0, red);
    m_translateYArrow = createArrow(1, green);
    m_translateZArrow = createArrow(2, blue);
    m_translateXYPlane = createPlane(0, 1, yellow);
    m_translateXZPlane = createPlane(0, 2, purple);
    m_translateYZPlane = createPlane(1, 2, cyan);
}

void Gizmo::createScaleMeshes() {
    int segments = 16;
    float thickness = 0.02f;
    float length = 0.9f;
    float cubeSize = 0.08f;

    auto createAxisLine = [&](int axis, const Vec3& color) -> std::unique_ptr<Mesh> {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        for (int i = 0; i <= segments; i++) {
            float angle = static_cast<float>(i) / segments * 2.0f * PI;
            float u = std::cos(angle) * thickness;
            float v = std::sin(angle) * thickness;
            Vec3 p0, p1, norm;
            
            if (axis == 0) { p0 = Vec3(0, u, v); p1 = Vec3(length, u, v); norm = Vec3(0, std::cos(angle), std::sin(angle)); }
            else if (axis == 1) { p0 = Vec3(u, 0, v); p1 = Vec3(u, length, v); norm = Vec3(std::cos(angle), 0, std::sin(angle)); }
            else { p0 = Vec3(u, v, 0); p1 = Vec3(u, v, length); norm = Vec3(std::cos(angle), std::sin(angle), 0); }

            vertices.push_back({p0, norm, color});
            vertices.push_back({p1, norm, color});
        }

        for (int i = 0; i < segments; i++) {
            unsigned int base = i * 2;
            indices.push_back(base); indices.push_back(base + 1); indices.push_back(base + 2);
            indices.push_back(base + 1); indices.push_back(base + 3); indices.push_back(base + 2);
        }
        return std::make_unique<Mesh>(vertices, indices);
    };

    auto createEndCube = [&](int axis, const Vec3& color) -> std::unique_ptr<Mesh> {
        Vec3 offset;
        if (axis == 0) offset = Vec3(length, 0, 0);
        else if (axis == 1) offset = Vec3(0, length, 0);
        else offset = Vec3(0, 0, length);

        auto mesh = Mesh::createCube(cubeSize, color);
        // Note: The mesh will be transformed when rendered
        return std::make_unique<Mesh>(std::move(mesh));
    };

    Vec3 red(1.0f, 0.2f, 0.2f), green(0.2f, 1.0f, 0.2f), blue(0.2f, 0.4f, 1.0f);
    Vec3 white(0.9f, 0.9f, 0.9f);

    m_scaleX = createAxisLine(0, red);
    m_scaleY = createAxisLine(1, green);
    m_scaleZ = createAxisLine(2, blue);
    m_scaleCubeX = createEndCube(0, red);
    m_scaleCubeY = createEndCube(1, green);
    m_scaleCubeZ = createEndCube(2, blue);
    m_scaleCenter = std::make_unique<Mesh>(Mesh::createCube(0.1f, white));
}

void Gizmo::createRotateMeshes() {
    int segments = 64;
    float radius = 1.0f;
    float thickness = 0.02f;

    auto createRing = [&](int axis, const Vec3& color) -> std::unique_ptr<Mesh> {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        for (int i = 0; i <= segments; i++) {
            float angle = static_cast<float>(i) / segments * 2.0f * PI;
            
            for (int j = 0; j <= 8; j++) {
                float tubeAngle = static_cast<float>(j) / 8 * 2.0f * PI;
                float tubeX = std::cos(tubeAngle) * thickness;
                float tubeY = std::sin(tubeAngle) * thickness;

                Vec3 pos, norm;
                float r = radius + tubeX;

                if (axis == 0) { // X - rotate around X axis
                    pos = Vec3(tubeY, r * std::cos(angle), r * std::sin(angle));
                    norm = Vec3(std::sin(tubeAngle), std::cos(tubeAngle) * std::cos(angle), std::cos(tubeAngle) * std::sin(angle));
                } else if (axis == 1) { // Y - rotate around Y axis
                    pos = Vec3(r * std::cos(angle), tubeY, r * std::sin(angle));
                    norm = Vec3(std::cos(tubeAngle) * std::cos(angle), std::sin(tubeAngle), std::cos(tubeAngle) * std::sin(angle));
                } else { // Z - rotate around Z axis
                    pos = Vec3(r * std::cos(angle), r * std::sin(angle), tubeY);
                    norm = Vec3(std::cos(tubeAngle) * std::cos(angle), std::cos(tubeAngle) * std::sin(angle), std::sin(tubeAngle));
                }

                vertices.push_back({pos, norm, color});
            }
        }

        for (int i = 0; i < segments; i++) {
            for (int j = 0; j < 8; j++) {
                unsigned int base = i * 9 + j;
                unsigned int next = base + 9;
                indices.push_back(base); indices.push_back(next); indices.push_back(base + 1);
                indices.push_back(base + 1); indices.push_back(next); indices.push_back(next + 1);
            }
        }

        return std::make_unique<Mesh>(vertices, indices);
    };

    Vec3 red(1.0f, 0.2f, 0.2f), green(0.2f, 1.0f, 0.2f), blue(0.2f, 0.4f, 1.0f);

    m_rotateX = createRing(0, red);
    m_rotateY = createRing(1, green);
    m_rotateZ = createRing(2, blue);
}

void Gizmo::render(const Camera& camera) {
    if (!m_target) return;

    switch (m_mode) {
        case GizmoMode::Translate: renderTranslate(camera); break;
        case GizmoMode::Scale: renderScale(camera); break;
        case GizmoMode::Rotate: renderRotate(camera); break;
    }
}

void Gizmo::renderTranslate(const Camera& camera) {
    glDisable(GL_DEPTH_TEST);
    
    Vec3 pos = m_target->getWorldPosition();
    float distance = (pos - camera.getPosition()).length();
    float scale = distance * 0.15f * m_size;

    m_shader->use();
    m_shader->setMat4("u_ViewProjection", camera.getViewProjectionMatrix());
    
    Mat4 model = Mat4::translate(pos) * Mat4::scale(Vec3(scale));
    m_shader->setMat4("u_Model", model);

    // Draw axes
    m_translateX->draw();
    m_translateY->draw();
    m_translateZ->draw();
    m_translateXArrow->draw();
    m_translateYArrow->draw();
    m_translateZArrow->draw();

    // Draw planes with transparency
    glEnable(GL_BLEND);
    m_translateXYPlane->draw();
    m_translateXZPlane->draw();
    m_translateYZPlane->draw();

    glEnable(GL_DEPTH_TEST);
}

void Gizmo::renderScale(const Camera& camera) {
    glDisable(GL_DEPTH_TEST);
    
    Vec3 pos = m_target->getWorldPosition();
    float distance = (pos - camera.getPosition()).length();
    float scale = distance * 0.15f * m_size;

    m_shader->use();
    m_shader->setMat4("u_ViewProjection", camera.getViewProjectionMatrix());
    
    Mat4 baseModel = Mat4::translate(pos) * Mat4::scale(Vec3(scale));
    m_shader->setMat4("u_Model", baseModel);

    m_scaleX->draw();
    m_scaleY->draw();
    m_scaleZ->draw();
    m_scaleCenter->draw();

    // Draw cubes at ends of each axis
    m_shader->setMat4("u_Model", Mat4::translate(pos + Vec3(scale * 0.9f, 0, 0)) * Mat4::scale(Vec3(scale * 0.08f)));
    m_scaleCubeX->draw();
    m_shader->setMat4("u_Model", Mat4::translate(pos + Vec3(0, scale * 0.9f, 0)) * Mat4::scale(Vec3(scale * 0.08f)));
    m_scaleCubeY->draw();
    m_shader->setMat4("u_Model", Mat4::translate(pos + Vec3(0, 0, scale * 0.9f)) * Mat4::scale(Vec3(scale * 0.08f)));
    m_scaleCubeZ->draw();

    glEnable(GL_DEPTH_TEST);
}

void Gizmo::renderRotate(const Camera& camera) {
    glDisable(GL_DEPTH_TEST);
    
    Vec3 pos = m_target->getWorldPosition();
    float distance = (pos - camera.getPosition()).length();
    float scale = distance * 0.15f * m_size;

    m_shader->use();
    m_shader->setMat4("u_ViewProjection", camera.getViewProjectionMatrix());
    
    Mat4 model = Mat4::translate(pos) * Mat4::scale(Vec3(scale));
    m_shader->setMat4("u_Model", model);

    m_rotateX->draw();
    m_rotateY->draw();
    m_rotateZ->draw();

    glEnable(GL_DEPTH_TEST);
}

GizmoAxis Gizmo::pickAxis(const Vec3& rayOrigin, const Vec3& rayDirection) {
    if (!m_target) return GizmoAxis::None;

    Vec3 gizmoPos = m_target->getWorldPosition();
    float threshold = 0.15f;

    // Check each axis
    float distX = rayAxisDistance(rayOrigin, rayDirection, gizmoPos, Vec3(1, 0, 0));
    float distY = rayAxisDistance(rayOrigin, rayDirection, gizmoPos, Vec3(0, 1, 0));
    float distZ = rayAxisDistance(rayOrigin, rayDirection, gizmoPos, Vec3(0, 0, 1));

    if (distX < threshold && distX < distY && distX < distZ) return GizmoAxis::X;
    if (distY < threshold && distY < distX && distY < distZ) return GizmoAxis::Y;
    if (distZ < threshold && distZ < distX && distZ < distY) return GizmoAxis::Z;

    return GizmoAxis::None;
}

bool Gizmo::beginDrag(const Vec3& rayOrigin, const Vec3& rayDirection, const Camera& camera) {
    if (!m_target) return false;

    m_activeAxis = pickAxis(rayOrigin, rayDirection);
    if (m_activeAxis == GizmoAxis::None) return false;

    m_isDragging = true;
    m_dragStartPos = m_target->getTransform().getPosition();
    m_dragStartScale = m_target->getTransform().getScale();
    m_dragStartRotation = m_target->getTransform().getRotation();

    Vec3 gizmoPos = m_target->getWorldPosition();

    // Determine the drag plane based on the active axis and camera direction
    Vec3 camDir = camera.getForward();
    switch (m_activeAxis) {
        case GizmoAxis::X:
            m_dragPlaneNormal = std::abs(camDir.y) > std::abs(camDir.z) ? Vec3(0, 1, 0) : Vec3(0, 0, 1);
            break;
        case GizmoAxis::Y:
            m_dragPlaneNormal = std::abs(camDir.x) > std::abs(camDir.z) ? Vec3(1, 0, 0) : Vec3(0, 0, 1);
            break;
        case GizmoAxis::Z:
            m_dragPlaneNormal = std::abs(camDir.x) > std::abs(camDir.y) ? Vec3(1, 0, 0) : Vec3(0, 1, 0);
            break;
        default:
            m_dragPlaneNormal = Vec3(0, 1, 0);
    }

    rayPlaneIntersection(rayOrigin, rayDirection, gizmoPos, m_dragPlaneNormal, m_dragStartPoint);
    return true;
}

void Gizmo::updateDrag(const Vec3& rayOrigin, const Vec3& rayDirection, const Camera& camera) {
    if (!m_isDragging || !m_target) return;

    Vec3 currentPoint;
    if (!rayPlaneIntersection(rayOrigin, rayDirection, m_dragStartPos, m_dragPlaneNormal, currentPoint)) return;

    Vec3 delta = currentPoint - m_dragStartPoint;

    switch (m_mode) {
        case GizmoMode::Translate: {
            Vec3 movement;
            switch (m_activeAxis) {
                case GizmoAxis::X: movement = Vec3(delta.x, 0, 0); break;
                case GizmoAxis::Y: movement = Vec3(0, delta.y, 0); break;
                case GizmoAxis::Z: movement = Vec3(0, 0, delta.z); break;
                default: break;
            }
            m_target->getTransform().setPosition(m_dragStartPos + movement);
            break;
        }
        case GizmoMode::Scale: {
            float scaleFactor = 1.0f;
            switch (m_activeAxis) {
                case GizmoAxis::X: scaleFactor = 1.0f + delta.x; break;
                case GizmoAxis::Y: scaleFactor = 1.0f + delta.y; break;
                case GizmoAxis::Z: scaleFactor = 1.0f + delta.z; break;
                default: break;
            }
            scaleFactor = std::max(0.1f, scaleFactor);
            Vec3 newScale = m_dragStartScale;
            switch (m_activeAxis) {
                case GizmoAxis::X: newScale.x *= scaleFactor; break;
                case GizmoAxis::Y: newScale.y *= scaleFactor; break;
                case GizmoAxis::Z: newScale.z *= scaleFactor; break;
                default: break;
            }
            m_target->getTransform().setScale(newScale);
            break;
        }
        case GizmoMode::Rotate: {
            float rotationAngle = 0;
            switch (m_activeAxis) {
                case GizmoAxis::X: rotationAngle = delta.y * 100.0f; break;
                case GizmoAxis::Y: rotationAngle = delta.x * 100.0f; break;
                case GizmoAxis::Z: rotationAngle = delta.x * 100.0f; break;
                default: break;
            }
            Vec3 newRotation = m_dragStartRotation;
            switch (m_activeAxis) {
                case GizmoAxis::X: newRotation.x += rotationAngle; break;
                case GizmoAxis::Y: newRotation.y += rotationAngle; break;
                case GizmoAxis::Z: newRotation.z += rotationAngle; break;
                default: break;
            }
            m_target->getTransform().setRotation(newRotation);
            break;
        }
    }
}

void Gizmo::endDrag() {
    m_isDragging = false;
    m_activeAxis = GizmoAxis::None;
}

bool Gizmo::rayPlaneIntersection(const Vec3& rayOrigin, const Vec3& rayDir, 
                                  const Vec3& planePoint, const Vec3& planeNormal, Vec3& intersection) {
    float denom = Vec3::dot(planeNormal, rayDir);
    if (std::abs(denom) < 0.0001f) return false;

    Vec3 p0l0 = planePoint - rayOrigin;
    float t = Vec3::dot(p0l0, planeNormal) / denom;
    
    if (t < 0) return false;
    
    intersection = rayOrigin + rayDir * t;
    return true;
}

float Gizmo::rayAxisDistance(const Vec3& rayOrigin, const Vec3& rayDir, 
                              const Vec3& axisOrigin, const Vec3& axisDir) {
    Vec3 w0 = rayOrigin - axisOrigin;
    float a = Vec3::dot(rayDir, rayDir);
    float b = Vec3::dot(rayDir, axisDir);
    float c = Vec3::dot(axisDir, axisDir);
    float d = Vec3::dot(rayDir, w0);
    float e = Vec3::dot(axisDir, w0);

    float denom = a * c - b * b;
    if (std::abs(denom) < 0.0001f) return std::numeric_limits<float>::max();

    float sc = (b * e - c * d) / denom;
    float tc = (a * e - b * d) / denom;

    // Clamp tc to axis length (0 to 1)
    tc = std::clamp(tc, 0.0f, 1.0f);

    Vec3 pointOnRay = rayOrigin + rayDir * sc;
    Vec3 pointOnAxis = axisOrigin + axisDir * tc;

    return (pointOnRay - pointOnAxis).length();
}

} // namespace Engine
