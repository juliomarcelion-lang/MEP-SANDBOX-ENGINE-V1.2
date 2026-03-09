#include "scene/Transform.h"
#include <cmath>

namespace Engine {

constexpr float DEG_TO_RAD = 3.14159265359f / 180.0f;

Transform::Transform()
    : m_position(Vec3::zero())
    , m_rotation(Vec3::zero())
    , m_scale(Vec3::one())
    , m_dirty(true)
{}

Transform::Transform(const Vec3& position, const Vec3& rotation, const Vec3& scale)
    : m_position(position)
    , m_rotation(rotation)
    , m_scale(scale)
    , m_dirty(true)
{}

void Transform::setPosition(const Vec3& position) {
    m_position = position;
    m_dirty = true;
}

void Transform::setRotation(const Vec3& rotation) {
    m_rotation = rotation;
    m_dirty = true;
}

void Transform::setScale(const Vec3& scale) {
    m_scale = scale;
    m_dirty = true;
}

void Transform::setScale(float uniformScale) {
    m_scale = Vec3(uniformScale, uniformScale, uniformScale);
    m_dirty = true;
}

void Transform::translate(const Vec3& translation) {
    m_position += translation;
    m_dirty = true;
}

void Transform::rotate(const Vec3& eulerAngles) {
    m_rotation += eulerAngles;
    m_dirty = true;
}

void Transform::scaleBy(const Vec3& factor) {
    m_scale.x *= factor.x;
    m_scale.y *= factor.y;
    m_scale.z *= factor.z;
    m_dirty = true;
}

Mat4 Transform::getMatrix() const {
    if (m_dirty) {
        updateMatrix();
    }
    return m_matrix;
}

Mat4 Transform::getInverseMatrix() const {
    return getMatrix().inverse();
}

Vec3 Transform::getForward() const {
    Mat4 rot = Mat4::rotate(m_rotation * DEG_TO_RAD);
    return Vec3(rot.m[8], rot.m[9], rot.m[10]) * -1.0f; // Forward is -Z
}

Vec3 Transform::getRight() const {
    Mat4 rot = Mat4::rotate(m_rotation * DEG_TO_RAD);
    return Vec3(rot.m[0], rot.m[1], rot.m[2]);
}

Vec3 Transform::getUp() const {
    Mat4 rot = Mat4::rotate(m_rotation * DEG_TO_RAD);
    return Vec3(rot.m[4], rot.m[5], rot.m[6]);
}

void Transform::lookAt(const Vec3& target, const Vec3& up) {
    Vec3 direction = (target - m_position).normalized();
    
    // Calculate pitch and yaw from direction
    float pitch = std::asin(-direction.y) / DEG_TO_RAD;
    float yaw = std::atan2(direction.x, direction.z) / DEG_TO_RAD;
    
    m_rotation = Vec3(pitch, yaw, 0);
    m_dirty = true;
}

void Transform::reset() {
    m_position = Vec3::zero();
    m_rotation = Vec3::zero();
    m_scale = Vec3::one();
    m_dirty = true;
}

void Transform::updateMatrix() const {
    Vec3 rotRad = m_rotation * DEG_TO_RAD;
    m_matrix = Mat4::translate(m_position) * Mat4::rotate(rotRad) * Mat4::scale(m_scale);
    m_dirty = false;
}

} // namespace Engine
