#pragma once
#include "math/Vec3.h"
#include "math/Mat4.h"

namespace Engine {

class Camera {
public:
    Camera(float fov = 45.0f, float aspect = 16.0f/9.0f, float nearPlane = 0.1f, float farPlane = 1000.0f);

    void update(float deltaTime);
    
    Mat4 getViewMatrix() const;
    Mat4 getProjectionMatrix() const;
    Mat4 getViewProjectionMatrix() const;

    void setPosition(const Vec3& position) { m_position = position; }
    void setTarget(const Vec3& target);
    void setAspectRatio(float aspect) { m_aspectRatio = aspect; updateProjection(); }

    const Vec3& getPosition() const { return m_position; }
    const Vec3& getForward() const { return m_front; }
    const Vec3& getRight() const { return m_right; }
    const Vec3& getUp() const { return m_up; }

    float getYaw() const { return m_yaw; }
    float getPitch() const { return m_pitch; }

    void processMouseMovement(float xoffset, float yoffset, bool constrainPitch = true);
    void processMouseScroll(float yoffset);
    void processKeyboard(float deltaTime);

    void orbit(float deltaYaw, float deltaPitch, const Vec3& target);

    float moveSpeed = 5.0f;
    float mouseSensitivity = 0.1f;
    float zoomSpeed = 2.0f;

private:
    Vec3 m_position;
    Vec3 m_front;
    Vec3 m_up;
    Vec3 m_right;
    Vec3 m_worldUp;

    float m_yaw;
    float m_pitch;

    float m_fov;
    float m_aspectRatio;
    float m_nearPlane;
    float m_farPlane;

    Mat4 m_projection;

    void updateCameraVectors();
    void updateProjection();
};

} // namespace Engine
