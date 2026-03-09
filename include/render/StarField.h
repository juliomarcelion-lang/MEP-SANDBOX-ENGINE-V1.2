#pragma once
#include "render/Shader.h"
#include "math/Mat4.h"
#include <memory>

namespace Engine {

class Camera;

// Renders a procedural star field as the space skybox.
// Stars are placed on a large sphere and rendered WITHOUT camera translation
// so they appear infinitely far away.
class StarField {
public:
    StarField();
    ~StarField();

    void init(unsigned int starCount = 4000);
    void render(const Camera& camera);
    void shutdown();

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    unsigned int m_starCount = 0;
    std::unique_ptr<Shader> m_shader;
};

} // namespace Engine
