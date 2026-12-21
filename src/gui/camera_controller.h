#pragma once

#include "perspective.cuh"
#include "types.cuh"

namespace futaba {

// Fly camera: WASD to move, Q/E for down/up, Shift to go faster, Ctrl to go slower,
// mouse drag to look around, scroll to zoom.
class CameraController {
public:
    static constexpr float kMinFov = 5.f;
    static constexpr float kMaxFov = 120.f;

    void lookAt(const Point3f& origin, const Point3f& target,
                const Vector3f& up, float fov);

    void setKey(int key, bool pressed);
    void setDragging(bool dragging) { m_dragging = dragging; }
    bool isDragging() const { return m_dragging; }

    // Each returns true if the view changed.
    bool update(float deltaSeconds);
    bool rotate(float dxPixels, float dyPixels);
    bool zoom(float scrollAmount);

    float moveSpeed() const { return m_moveSpeed; }
    void  setMoveSpeed(float unitsPerSecond) { m_moveSpeed = unitsPerSecond; }

    float fov() const { return m_fov; }
    void  setFov(float fov);

    float aperture() const { return m_aperture; }
    void  setAperture(float radius) { m_aperture = radius; }

    float focusDistance() const { return m_focusDistance; }
    void  setFocusDistance(float distance) { m_focusDistance = distance; }

    PerspectiveCamera camera(float aspect) const;

private:
    Vector3f m_position = Vector3f(0.f, 0.f, 2.5f);
    Vector3f m_forward  = Vector3f(0.f, 0.f, -1.f);
    Vector3f m_up       = Vector3f(0.f, 1.f, 0.f);
    float    m_fov      = 39.3077f;
    float    m_aperture      = 0.f;
    float    m_focusDistance = 1.f;

    float m_moveSpeed   = 2.f;
    float m_lookSpeed   = 0.15f;
    float m_zoomSpeed   = 2.f;
    bool  m_keys[512]   = {};
    bool  m_dragging    = false;
};

} // namespace futaba
