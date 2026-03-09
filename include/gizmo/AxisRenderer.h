#pragma once
#include "math/Vec3.h"
#include "math/Mat4.h"
#include "render/Mesh.h"
#include "render/Shader.h"
#include <memory>

namespace Engine {

class Camera;

class AxisRenderer {
public:
    AxisRenderer();
    ~AxisRenderer();

    void init();
    void render(const Camera& camera, const Vec3& position = Vec3::zero(), float scale = 1.0f);
    void renderScreenAxis(const Camera& camera, int screenWidth, int screenHeight);

private:
    std::unique_ptr<Mesh> m_xAxis;
    std::unique_ptr<Mesh> m_yAxis;
    std::unique_ptr<Mesh> m_zAxis;
    std::unique_ptr<Mesh> m_xArrowHead;
    std::unique_ptr<Mesh> m_yArrowHead;
    std::unique_ptr<Mesh> m_zArrowHead;
    std::unique_ptr<Shader> m_shader;

    void createAxisMeshes();
};

} // namespace Engine
