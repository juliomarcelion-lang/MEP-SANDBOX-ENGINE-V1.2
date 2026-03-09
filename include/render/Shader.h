#pragma once
#include "math/Vec3.h"
#include "math/Mat4.h"
#include <string>

namespace Engine {

class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    void use() const;
    void unbind() const;

    // Uniform setters
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const Vec3& value) const;
    void setVec3(const std::string& name, float x, float y, float z) const;
    void setVec4(const std::string& name, float x, float y, float z, float w) const;
    void setMat4(const std::string& name, const Mat4& mat) const;

    unsigned int getID() const { return m_id; }

private:
    unsigned int m_id;

    std::string loadShaderSource(const std::string& path);
    unsigned int compileShader(unsigned int type, const std::string& source);
    void checkCompileErrors(unsigned int shader, const std::string& type);
    int getUniformLocation(const std::string& name) const;
};

} // namespace Engine
