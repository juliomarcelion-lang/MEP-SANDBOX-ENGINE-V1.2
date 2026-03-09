#pragma once
#include "scene/Transform.h"
#include "render/Mesh.h"
#include "math/Vec3.h"
#include <string>
#include <memory>
#include <vector>

namespace Engine {

enum class PrimitiveType {
    Cube,
    Sphere,
    Cylinder,
    Cone,
    Plane
};

class SceneObject {
public:
    SceneObject(const std::string& name = "Object");
    ~SceneObject();

    // Identity
    const std::string& getName() const { return m_name; }
    void setName(const std::string& name) { m_name = name; }
    unsigned int getID() const { return m_id; }

    // Transform
    Transform& getTransform() { return m_transform; }
    const Transform& getTransform() const { return m_transform; }

    // Mesh
    void setMesh(std::unique_ptr<Mesh> mesh);
    void setPrimitive(PrimitiveType type, float size = 1.0f);
    Mesh* getMesh() { return m_mesh.get(); }
    const Mesh* getMesh() const { return m_mesh.get(); }

    // Visual properties
    void setColor(const Vec3& color) { m_color = color; }
    const Vec3& getColor() const { return m_color; }
    void setVisible(bool visible) { m_visible = visible; }
    bool isVisible() const { return m_visible; }
    void setSelected(bool selected) { m_selected = selected; }
    bool isSelected() const { return m_selected; }
    void setTerrain(bool terrain) { m_isTerrain = terrain; }
    bool isTerrain() const { return m_isTerrain; }

    // Hierarchy
    void addChild(std::shared_ptr<SceneObject> child);
    void removeChild(SceneObject* child);
    SceneObject* getParent() { return m_parent; }
    const std::vector<std::shared_ptr<SceneObject>>& getChildren() const { return m_children; }

    // World transform (including parent transforms)
    Mat4 getWorldMatrix() const;
    Vec3 getWorldPosition() const;

    // Bounds
    float getBoundingRadius() const { return m_boundingRadius; }

private:
    static unsigned int s_nextID;
    
    unsigned int m_id;
    std::string m_name;
    Transform m_transform;
    std::unique_ptr<Mesh> m_mesh;
    Vec3 m_color;
    bool m_visible;
    bool m_selected;
    bool m_isTerrain;
    float m_boundingRadius;

    SceneObject* m_parent;
    std::vector<std::shared_ptr<SceneObject>> m_children;
};

} // namespace Engine
