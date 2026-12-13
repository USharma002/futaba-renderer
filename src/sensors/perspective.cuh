#pragma once

#include "warp.cuh"
#include "types.cuh"
#include "common.cuh"
#include "sampler.cuh"
#include "ray.cuh"
#include <cmath>

namespace futaba {

class PerspectiveCamera {
public:
    Point3f  position;

    // Orthonormal camera frame in world space
    Vector3f forward;
    Vector3f right;
    Vector3f trueUp;

    float tanHalfFovY;
    float aspectRatio;

    // Thin lens (apertureRadius = 0 is a pinhole)
    float apertureRadius = 0.f;
    float focusDistance  = 1.f;

    HD PerspectiveCamera() {
        init(Point3f(0, 0, 5), Point3f(0, 0, 0), Vector3f(0, 1, 0), 45.0f, 16.0f / 9.0f);
    }

    HD PerspectiveCamera(float fovY, float aspect) {
        init(Point3f(0, 0, 5), Point3f(0, 0, 0), Vector3f(0, 1, 0), fovY, aspect);
    }

    HD PerspectiveCamera(Point3f pos, Point3f target, Vector3f up, float fovY, float aspect) {
        init(pos, target, up, fovY, aspect);
    }

    HD void init(Point3f pos, Point3f target, Vector3f up, float fovY, float aspect) {
        position    = pos;
        aspectRatio = aspect;

        forward = normalize(target - position);
        right   = normalize(cross(forward, up));
        trueUp  = cross(right, forward);

        tanHalfFovY = tanf(degToRad(fovY) / 2.0f);
    }

    // (u, v) in [0, 1]^2, with (0, 0) at the top-left of the image
    HD Ray3f sampleRay(float u, float v, Point2f lensSample) const {
        float px = (2.0f * u - 1.0f) * aspectRatio * tanHalfFovY;
        float py = (1.0f - 2.0f * v) * tanHalfFovY;

        Vector3f dPlane = right * px + trueUp * py + forward;
        
        // Pinhole
        if (apertureRadius <= 0.0f) {
            return Ray3f(position, normalize(dPlane));
        }        
        
        // Sample on lens surface  
        Point2f disk = Warp::squareToUniformDisk(lensSample);
        Vector3f lensOffset = right  * (disk.x * apertureRadius)
                            + trueUp * (disk.y * apertureRadius);
        
        // Point on the flat focus plane (relative to camera position)
        Vector3f focusOffset = dPlane * focusDistance;

        // Ray originates on the lens disk and aims at the focus plane point
        Point3f  origin = position + lensOffset;
        Vector3f dir    = normalize(focusOffset - lensOffset);

        return Ray3f(origin, dir);
    }

    HD void setFov(float newFovY) {
        tanHalfFovY = tanf(degToRad(newFovY) / 2.0f);
    }

    HD void setAperture(float radius) {
        apertureRadius = radius;
    }

    HD void setFocusDistance(float distance) {
        focusDistance = distance;
    }
    HD void setPosition(const Point3f& pos) {
        position = pos;
    }

    // Undefined if the new forward is parallel to trueUp
    HD void setTarget(const Point3f& target) {
        forward = normalize(target - position);
        right   = normalize(cross(forward, trueUp));
        trueUp  = cross(right, forward);
    }

    HD void setUp(const Vector3f& up) {
        right  = normalize(cross(forward, up));
        trueUp = cross(right, forward);
    }
};

} // namespace futaba
