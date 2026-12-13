#pragma once

#include "common.cuh"

namespace futaba {

// Orthonormal basis (s, t, n). In local coordinates n is the z axis, so
// v.z is cos theta for a unit vector v.
struct Frame {
    Vector3f s;   // tangent
    Vector3f t;   // bitangent
    Vector3f n;   // normal

    HD Frame() : s(1.f, 0.f, 0.f), t(0.f, 1.f, 0.f), n(0.f, 0.f, 1.f) {}

    HD explicit Frame(const Vector3f& normal) {
        setFromNormal(normal);
    }

    // s follows the tangent, made perpendicular to the normal. If the tangent
    // is (nearly) parallel to the normal, any tangent is chosen instead.
    HD Frame(const Vector3f& normal, const Vector3f& tangent) {
        n = normalize(normal);

        const Vector3f tangentInPlane = tangent - n * dot(n, tangent);
        const float    lengthSquared  = dot(tangentInPlane, tangentInPlane);
        
        if (lengthSquared < 1e-20f) {
            setFromNormal(normal);
            return;
        }
        
        s = tangentInPlane / sqrtf(lengthSquared);
        t = cross(n, s);
    }

    // Builds s and t from n alone (Duff et al. 2017, "Building an Orthonormal Basis, Revisited")
    HD void setFromNormal(const Vector3f& normal) {
        n = normalize(normal);
        
        const float sign = n.z >= 0.f ? 1.f : -1.f;
        const float a    = -1.f / (sign + n.z);
        const float b    = n.x * n.y * a;

        s = Vector3f(1.f + sign * n.x * n.x * a, sign * b, -sign * n.x);
        t = Vector3f(b, sign + n.y * n.y * a, -n.y);
    }

    // The functions below take vectors in local coordinates
    HD static float cos_theta(const Vector3f& v) {
        return v.z;
    }

    HD static float abs_cos_theta(const Vector3f& v) {
        return fabsf(v.z);
    }

    // Mirror reflection about the normal
    HD static Vector3f reflect(const Vector3f& v) {
        return Vector3f(-v.x, -v.y, v.z);
    }

    // Refracts wo through the surface; eta is the IOR on wo's side over the IOR
    // on the other side. Returns false on total internal reflection.
    HD static bool refract(const Vector3f& wo, float eta, Vector3f& wi) {

        const float cosO      = wo.z;
        const float sin2Theta = eta * eta * (1.f - cosO * cosO);
        
        if (sin2Theta >= 1.f)
            return false;

        const float cosT = sqrtf(1.f - sin2Theta);
        wi = Vector3f(-eta * wo.x, -eta * wo.y, cosO > 0.f ? -cosT : cosT);
        
        return true;
    }

    HD Vector3f to_local(const Vector3f& v) const {
        return Vector3f(dot(v, s), dot(v, t), dot(v, n));
    }

    HD Vector3f to_world(const Vector3f& v) const {
        return s * v.x + t * v.y + n * v.z;
    }
};

} // namespace futaba
