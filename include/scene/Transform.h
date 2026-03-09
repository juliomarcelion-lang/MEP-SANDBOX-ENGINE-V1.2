#pragma once
#include "math/Vec3.h"
#include "math/Mat4.h"

namespace Engine {

class Transform {
public:
    Transform();
    Transform(const Vec3& position, const Vec3& rotation = Vec3::zero(), const Vec3& scale = Vec3::one());

    // Getters
    const Vec3& getPosition() const { return m_position; }
    const Vec3& getRotation() const { return m_rotation; }
    const Vec3& getScale() const { return m_scale; }

    // Setters
    void setPosition(const Vec3& position);
    void setRotation(const Vec3& rotation);
    void setScale(const Vec3& scale);
    void setScale(float uniformScale);

    // Transforms
    void translate(const Vec3& translation);
    void rotate(const Vec3& eulerAngles);
    void scaleBy(const Vec3& factor);

    // Get the matrix
    Mat4 getMatrix() const;
    Mat4 getInverseMatrix() const;

    // Direction vectors
    Vec3 getForward() const;
    Vec3 getRight() const;
    Vec3 getUp() const;

    // Look at target
    void lookAt(const Vec3& target, const Vec3& up = Vec3::up());

    // Reset to identity
    void reset();

private:
    Vec3 m_position;
    Vec3 m_rotation; // Euler angles in degrees
    Vec3 m_scale;
    
    mutable Mat4 m_matrix;
    mutable bool m_dirty;

    void updateMatrix() const;
};

} // namespace Engine
