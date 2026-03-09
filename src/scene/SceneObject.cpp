#include "scene/SceneObject.h"
#include <algorithm>

namespace Engine {

unsigned int SceneObject::s_nextID = 1;

SceneObject::SceneObject(const std::string& name)
    : m_id(s_nextID++)
    , m_name(name)
    , m_color(0.8f, 0.8f, 0.8f)
    , m_visible(true)
    , m_selected(false)
    , m_isTerrain(false)
    , m_boundingRadius(0.5f)
    , m_parent(nullptr)
{}

SceneObject::~SceneObject() {
    // Orphan children
    for (auto& child : m_children) {
        child->m_parent = nullptr;
    }
}

void SceneObject::setMesh(std::unique_ptr<Mesh> mesh) {
    m_mesh = std::move(mesh);
}

void SceneObject::setPrimitive(PrimitiveType type, float size) {
    switch (type) {
        case PrimitiveType::Cube:
            m_mesh = std::make_unique<Mesh>(Mesh::createCube(size, m_color));
            m_boundingRadius = size * 0.866f; // sqrt(3)/2
            break;
        case PrimitiveType::Sphere:
            m_mesh = std::make_unique<Mesh>(Mesh::createSphere(size / 2.0f, 32, m_color));
            m_boundingRadius = size / 2.0f;
            break;
        case PrimitiveType::Cylinder:
            m_mesh = std::make_unique<Mesh>(Mesh::createCylinder(size / 2.0f, size, 32, m_color));
            m_boundingRadius = size * 0.707f;
            break;
        case PrimitiveType::Cone:
            m_mesh = std::make_unique<Mesh>(Mesh::createCone(size / 2.0f, size, 32, m_color));
            m_boundingRadius = size * 0.707f;
            break;
        case PrimitiveType::Plane:
            m_mesh = std::make_unique<Mesh>(Mesh::createPlane(size, m_color));
            m_boundingRadius = size * 0.707f;
            break;
    }
}

void SceneObject::addChild(std::shared_ptr<SceneObject> child) {
    if (child->m_parent) {
        child->m_parent->removeChild(child.get());
    }
    child->m_parent = this;
    m_children.push_back(child);
}

void SceneObject::removeChild(SceneObject* child) {
    auto it = std::find_if(m_children.begin(), m_children.end(),
        [child](const std::shared_ptr<SceneObject>& obj) { return obj.get() == child; });
    
    if (it != m_children.end()) {
        (*it)->m_parent = nullptr;
        m_children.erase(it);
    }
}

Mat4 SceneObject::getWorldMatrix() const {
    Mat4 localMatrix = m_transform.getMatrix();
    if (m_parent) {
        return m_parent->getWorldMatrix() * localMatrix;
    }
    return localMatrix;
}

Vec3 SceneObject::getWorldPosition() const {
    Mat4 worldMat = getWorldMatrix();
    return Vec3(worldMat.m[12], worldMat.m[13], worldMat.m[14]);
}

} // namespace Engine
