#pragma once
#include "math/Vec3.h"
#include "math/Mat4.h"
#include "render/Mesh.h"
#include "render/Shader.h"
#include <memory>

namespace Engine {

class Camera;
class SceneObject;

enum class GizmoMode {
    Translate,
    Rotate,
    Scale
};

enum class GizmoAxis {
    None,
    X,
    Y,
    Z,
    XY,
    XZ,
    YZ,
    All
};

class Gizmo {
public:
    Gizmo();
    ~Gizmo();

    void init();
    void setTarget(SceneObject* target) { m_target = target; }
    SceneObject* getTarget() { return m_target; }

    void setMode(GizmoMode mode) { m_mode = mode; }
    GizmoMode getMode() const { return m_mode; }

    void render(const Camera& camera);

    // Interaction
    bool beginDrag(const Vec3& rayOrigin, const Vec3& rayDirection, const Camera& camera);
    void updateDrag(const Vec3& rayOrigin, const Vec3& rayDirection, const Camera& camera);
    void endDrag();
    bool isDragging() const { return m_isDragging; }

    // Picking
    GizmoAxis pickAxis(const Vec3& rayOrigin, const Vec3& rayDirection);

    // Settings
    void setSize(float size) { m_size = size; }
    float getSize() const { return m_size; }

private:
    SceneObject* m_target;
    GizmoMode m_mode;
    GizmoAxis m_activeAxis;
    GizmoAxis m_hoveredAxis;

    float m_size;
    bool m_isDragging;
    Vec3 m_dragStartPos;
    Vec3 m_dragStartScale;
    Vec3 m_dragStartRotation;
    Vec3 m_dragPlaneNormal;
    Vec3 m_dragStartPoint;

    // Translation gizmo meshes
    std::unique_ptr<Mesh> m_translateX;
    std::unique_ptr<Mesh> m_translateY;
    std::unique_ptr<Mesh> m_translateZ;
    std::unique_ptr<Mesh> m_translateXArrow;
    std::unique_ptr<Mesh> m_translateYArrow;
    std::unique_ptr<Mesh> m_translateZArrow;
    std::unique_ptr<Mesh> m_translateXYPlane;
    std::unique_ptr<Mesh> m_translateXZPlane;
    std::unique_ptr<Mesh> m_translateYZPlane;

    // Scale gizmo meshes
    std::unique_ptr<Mesh> m_scaleX;
    std::unique_ptr<Mesh> m_scaleY;
    std::unique_ptr<Mesh> m_scaleZ;
    std::unique_ptr<Mesh> m_scaleCubeX;
    std::unique_ptr<Mesh> m_scaleCubeY;
    std::unique_ptr<Mesh> m_scaleCubeZ;
    std::unique_ptr<Mesh> m_scaleCenter;

    // Rotation gizmo meshes
    std::unique_ptr<Mesh> m_rotateX;
    std::unique_ptr<Mesh> m_rotateY;
    std::unique_ptr<Mesh> m_rotateZ;

    std::unique_ptr<Shader> m_shader;

    void createTranslateMeshes();
    void createScaleMeshes();
    void createRotateMeshes();

    void renderTranslate(const Camera& camera);
    void renderScale(const Camera& camera);
    void renderRotate(const Camera& camera);

    Vec3 getGizmoColor(GizmoAxis axis, bool hovered = false);
    bool rayPlaneIntersection(const Vec3& rayOrigin, const Vec3& rayDir, 
                              const Vec3& planePoint, const Vec3& planeNormal, Vec3& intersection);
    float rayAxisDistance(const Vec3& rayOrigin, const Vec3& rayDir, 
                          const Vec3& axisOrigin, const Vec3& axisDir);
};

} // namespace Engine
