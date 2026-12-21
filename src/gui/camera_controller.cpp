#include "camera_controller.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

namespace futaba {

void CameraController::lookAt(const Point3f& origin, const Point3f& target,
                              const Vector3f& up, float fov) {
    m_position = Vector3f(origin.x, origin.y, origin.z);
    m_forward  = normalize(target - origin);
    m_up       = normalize(up);
    setFov(fov);
}

void CameraController::setKey(int key, bool pressed) {
    if (key >= 0 && key < (int)(sizeof(m_keys) / sizeof(m_keys[0])))
        m_keys[key] = pressed;
}

bool CameraController::update(float deltaSeconds) {
    const Vector3f right = normalize(cross(m_forward, m_up));

    Vector3f direction(0.f);
    if (m_keys[GLFW_KEY_W]) direction += m_forward;
    if (m_keys[GLFW_KEY_S]) direction += -m_forward;
    if (m_keys[GLFW_KEY_D]) direction += right;
    if (m_keys[GLFW_KEY_A]) direction += -right;
    if (m_keys[GLFW_KEY_E]) direction += m_up;
    if (m_keys[GLFW_KEY_Q]) direction += -m_up;

    if (direction.lengthSquared() == 0.f)
        return false;

    float speed = m_moveSpeed * deltaSeconds;
    if (m_keys[GLFW_KEY_LEFT_SHIFT])
        speed *= 3.f;
    if (m_keys[GLFW_KEY_LEFT_CONTROL])
        speed *= 0.02f;

    m_position += direction * speed;
    return true;
}

bool CameraController::rotate(float dxPixels, float dyPixels) {
    const float yaw   = -dxPixels * m_lookSpeed;
    const float pitch = -dyPixels * m_lookSpeed;

    m_forward = normalize(Matrix4f::rotate(m_up, yaw) * m_forward);

    const Vector3f right = normalize(cross(m_forward, m_up));
    const Vector3f pitched = normalize(Matrix4f::rotate(right, pitch) * m_forward);

    if (std::abs(dot(pitched, m_up)) < 0.99f)
        m_forward = pitched;
    return true;
}

bool CameraController::zoom(float scrollAmount) {
    const float before = m_fov;
    setFov(m_fov - scrollAmount * m_zoomSpeed);
    return m_fov != before;
}

void CameraController::setFov(float fov) {
    m_fov = std::clamp(fov, kMinFov, kMaxFov);
}

PerspectiveCamera CameraController::camera(float aspect) const {
    const Point3f origin(m_position.x, m_position.y, m_position.z);
    PerspectiveCamera cam(origin, origin + m_forward, m_up, m_fov, aspect);
    cam.setAperture(m_aperture);
    cam.setFocusDistance(m_focusDistance);
    return cam;
}

} // namespace futaba
