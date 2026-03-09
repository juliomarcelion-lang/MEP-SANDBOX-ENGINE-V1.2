#include "render/Camera.h"
#include "input/Input.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <algorithm>

namespace Engine {

constexpr float PI = 3.14159265359f;
constexpr float DEG_TO_RAD = PI / 180.0f;

Camera::Camera(float fov, float aspect, float nearPlane, float farPlane)
    : m_position(0, 5, 10)
    , m_front(0, 0, -1)
    , m_up(0, 1, 0)
    , m_worldUp(0, 1, 0)
    , m_yaw(-90.0f)
    , m_pitch(-20.0f)
    , m_fov(fov)
    , m_aspectRatio(aspect)
    , m_nearPlane(nearPlane)
    , m_farPlane(farPlane)
{
    updateCameraVectors();
    updateProjection();
}

void Camera::update(float deltaTime) {
    processKeyboard(deltaTime);
}

Mat4 Camera::getViewMatrix() const {
    return Mat4::lookAt(m_position, m_position + m_front, m_up);
}

Mat4 Camera::getProjectionMatrix() const {
    return m_projection;
}

Mat4 Camera::getViewProjectionMatrix() const {
    return m_projection * getViewMatrix();
}

void Camera::setTarget(const Vec3& target) {
    Vec3 direction = (target - m_position).normalized();
    m_pitch = std::asin(direction.y) / DEG_TO_RAD;
    m_yaw = std::atan2(direction.z, direction.x) / DEG_TO_RAD;
    updateCameraVectors();
}

void Camera::processMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
    xoffset *= mouseSensitivity;
    yoffset *= mouseSensitivity;

    m_yaw += xoffset;
    m_pitch -= yoffset;

    if (constrainPitch) {
        m_pitch = std::clamp(m_pitch, -89.0f, 89.0f);
    }

    updateCameraVectors();
}

void Camera::processMouseScroll(float yoffset) {
    m_fov -= yoffset * zoomSpeed;
    m_fov = std::clamp(m_fov, 1.0f, 90.0f);
    updateProjection();
}

void Camera::processKeyboard(float deltaTime) {
    float velocity = moveSpeed * deltaTime;

    if (Input::isKeyPressed(GLFW_KEY_W))
        m_position += m_front * velocity;
    if (Input::isKeyPressed(GLFW_KEY_S))
        m_position -= m_front * velocity;
    if (Input::isKeyPressed(GLFW_KEY_A))
        m_position -= m_right * velocity;
    if (Input::isKeyPressed(GLFW_KEY_D))
        m_position += m_right * velocity;
    if (Input::isKeyPressed(GLFW_KEY_E))
        m_position += m_worldUp * velocity;
    if (Input::isKeyPressed(GLFW_KEY_Q))
        m_position -= m_worldUp * velocity;

    // Shift for faster movement
    if (Input::isKeyPressed(GLFW_KEY_LEFT_SHIFT)) {
        float boost = 2.5f;
        if (Input::isKeyPressed(GLFW_KEY_W))
            m_position += m_front * velocity * (boost - 1);
        if (Input::isKeyPressed(GLFW_KEY_S))
            m_position -= m_front * velocity * (boost - 1);
        if (Input::isKeyPressed(GLFW_KEY_A))
            m_position -= m_right * velocity * (boost - 1);
        if (Input::isKeyPressed(GLFW_KEY_D))
            m_position += m_right * velocity * (boost - 1);
    }
}

void Camera::orbit(float deltaYaw, float deltaPitch, const Vec3& target) {
    // Get current distance from target
    Vec3 offset = m_position - target;
    float distance = offset.length();

    // Update angles
    m_yaw += deltaYaw;
    m_pitch += deltaPitch;
    m_pitch = std::clamp(m_pitch, -89.0f, 89.0f);

    // Calculate new position
    float yawRad = m_yaw * DEG_TO_RAD;
    float pitchRad = m_pitch * DEG_TO_RAD;

    m_position.x = target.x + distance * std::cos(pitchRad) * std::cos(yawRad);
    m_position.y = target.y + distance * std::sin(pitchRad);
    m_position.z = target.z + distance * std::cos(pitchRad) * std::sin(yawRad);

    // Look at target
    setTarget(target);
}

void Camera::updateCameraVectors() {
    float yawRad = m_yaw * DEG_TO_RAD;
    float pitchRad = m_pitch * DEG_TO_RAD;

    m_front.x = std::cos(yawRad) * std::cos(pitchRad);
    m_front.y = std::sin(pitchRad);
    m_front.z = std::sin(yawRad) * std::cos(pitchRad);
    m_front.normalize();

    m_right = Vec3::cross(m_front, m_worldUp).normalized();
    m_up = Vec3::cross(m_right, m_front).normalized();
}

void Camera::updateProjection() {
    m_projection = Mat4::perspective(m_fov * DEG_TO_RAD, m_aspectRatio, m_nearPlane, m_farPlane);
}

} // namespace Engine
