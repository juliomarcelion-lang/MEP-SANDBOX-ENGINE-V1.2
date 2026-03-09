#pragma once
#include "scene/SceneObject.h"
#include <vector>
#include <memory>
#include <functional>

namespace Engine {

class Renderer;
class Camera;

class Scene {
public:
    Scene();
    ~Scene();

    // Object management
    std::shared_ptr<SceneObject> createObject(const std::string& name = "Object");
    std::shared_ptr<SceneObject> createPrimitive(PrimitiveType type, const std::string& name = "");
    void addObject(std::shared_ptr<SceneObject> object);
    void removeObject(SceneObject* object);
    void clear();

    // Queries
    SceneObject* findObjectByName(const std::string& name);
    SceneObject* findObjectByID(unsigned int id);
    const std::vector<std::shared_ptr<SceneObject>>& getObjects() const { return m_objects; }
    
    // Selection
    void selectObject(SceneObject* object);
    void deselectAll();
    SceneObject* getSelectedObject() { return m_selectedObject; }
    const SceneObject* getSelectedObject() const { return m_selectedObject; }

    // Rendering
    void render(Renderer& renderer, float time = 0.0f);

    // Ray picking
    SceneObject* pickObject(const Vec3& rayOrigin, const Vec3& rayDirection);

    // Iteration
    void forEachObject(const std::function<void(SceneObject&)>& callback);

private:
    std::vector<std::shared_ptr<SceneObject>> m_objects;
    SceneObject* m_selectedObject;

    bool rayIntersectsSphere(const Vec3& rayOrigin, const Vec3& rayDir, 
                             const Vec3& sphereCenter, float radius, float& t);
};

} // namespace Engine
