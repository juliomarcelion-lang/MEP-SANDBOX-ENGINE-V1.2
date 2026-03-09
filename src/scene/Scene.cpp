#include "scene/Scene.h"
#include "render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace Engine {

Scene::Scene() : m_selectedObject(nullptr) {}

Scene::~Scene() {
    clear();
}

std::shared_ptr<SceneObject> Scene::createObject(const std::string& name) {
    auto object = std::make_shared<SceneObject>(name);
    m_objects.push_back(object);
    return object;
}

std::shared_ptr<SceneObject> Scene::createPrimitive(PrimitiveType type, const std::string& name) {
    std::string objName = name;
    if (objName.empty()) {
        switch (type) {
            case PrimitiveType::Cube: objName = "Cube"; break;
            case PrimitiveType::Sphere: objName = "Sphere"; break;
            case PrimitiveType::Cylinder: objName = "Cylinder"; break;
            case PrimitiveType::Cone: objName = "Cone"; break;
            case PrimitiveType::Plane: objName = "Plane"; break;
        }
    }
    
    auto object = createObject(objName);
    object->setPrimitive(type);
    return object;
}

void Scene::addObject(std::shared_ptr<SceneObject> object) {
    m_objects.push_back(object);
}

void Scene::removeObject(SceneObject* object) {
    if (m_selectedObject == object) {
        m_selectedObject = nullptr;
    }
    
    auto it = std::find_if(m_objects.begin(), m_objects.end(),
        [object](const std::shared_ptr<SceneObject>& obj) { return obj.get() == object; });
    
    if (it != m_objects.end()) {
        m_objects.erase(it);
    }
}

void Scene::clear() {
    m_selectedObject = nullptr;
    m_objects.clear();
}

SceneObject* Scene::findObjectByName(const std::string& name) {
    for (auto& obj : m_objects) {
        if (obj->getName() == name) return obj.get();
    }
    return nullptr;
}

SceneObject* Scene::findObjectByID(unsigned int id) {
    for (auto& obj : m_objects) {
        if (obj->getID() == id) return obj.get();
    }
    return nullptr;
}

void Scene::selectObject(SceneObject* object) {
    if (m_selectedObject) {
        m_selectedObject->setSelected(false);
    }
    m_selectedObject = object;
    if (m_selectedObject) {
        m_selectedObject->setSelected(true);
    }
}

void Scene::deselectAll() {
    if (m_selectedObject) {
        m_selectedObject->setSelected(false);
        m_selectedObject = nullptr;
    }
}

void Scene::render(Renderer& renderer, float time) {
    // Draw grid first
    renderer.drawGrid();

    // Draw all objects
    for (auto& object : m_objects) {
        if (!object->isVisible() || !object->getMesh()) continue;

        Mat4 worldMatrix = object->getWorldMatrix();
        Vec3 color = object->getColor();

        if (object->isTerrain()) {
            renderer.drawTerrain(*object->getMesh(), worldMatrix, time);
        } else if (object->isSelected()) {
            renderer.drawMesh(*object->getMesh(), worldMatrix, color);
            renderer.drawMeshWireframe(*object->getMesh(), 
                Mat4::translate(object->getWorldPosition()) * 
                Mat4::scale(Vec3(1.02f, 1.02f, 1.02f)) * 
                Mat4::rotate(object->getTransform().getRotation() * 0.0174533f),
                Vec3(1.0f, 0.8f, 0.2f));
        } else {
            renderer.drawMesh(*object->getMesh(), worldMatrix, color);
        }

        // Render children
        for (auto& child : object->getChildren()) {
            if (child->isVisible() && child->getMesh()) {
                renderer.drawMesh(*child->getMesh(), child->getWorldMatrix(), child->getColor());
            }
        }
    }
}

SceneObject* Scene::pickObject(const Vec3& rayOrigin, const Vec3& rayDirection) {
    SceneObject* closest = nullptr;
    float closestT = std::numeric_limits<float>::max();

    for (auto& object : m_objects) {
        if (!object->isVisible()) continue;

        Vec3 center = object->getWorldPosition();
        float radius = object->getBoundingRadius() * object->getTransform().getScale().x;
        float t;

        if (rayIntersectsSphere(rayOrigin, rayDirection, center, radius, t)) {
            if (t > 0 && t < closestT) {
                closestT = t;
                closest = object.get();
            }
        }
    }

    return closest;
}

void Scene::forEachObject(const std::function<void(SceneObject&)>& callback) {
    for (auto& object : m_objects) {
        callback(*object);
    }
}

bool Scene::rayIntersectsSphere(const Vec3& rayOrigin, const Vec3& rayDir, 
                                 const Vec3& sphereCenter, float radius, float& t) {
    Vec3 oc = rayOrigin - sphereCenter;
    float a = Vec3::dot(rayDir, rayDir);
    float b = 2.0f * Vec3::dot(oc, rayDir);
    float c = Vec3::dot(oc, oc) - radius * radius;
    float discriminant = b * b - 4 * a * c;

    if (discriminant < 0) {
        return false;
    }

    t = (-b - std::sqrt(discriminant)) / (2.0f * a);
    return true;
}

} // namespace Engine
