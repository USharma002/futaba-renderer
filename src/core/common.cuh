#pragma once

#include "types.cuh"
#include <cmath>
#include <limits>

namespace futaba {

// -----------------------------------------------------------------------------
// Constants 
//
// Each has its own guard: <cmath> may already define M_PI (as a double), and
// that must not stop the others from being defined.
// -----------------------------------------------------------------------------
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
#ifndef INV_PI
#define INV_PI 0.31830988618379067154f
#endif
#ifndef INV_TWOPI
#define INV_TWOPI 0.15915494309189533577f
#endif
#ifndef INV_FOURPI
#define INV_FOURPI 0.07957747154594766788f
#endif
#ifndef SQRT_TWO
#define SQRT_TWO 1.41421356237309504880f
#endif
#ifndef INV_SQRT_TWO
#define INV_SQRT_TWO 0.70710678118654752440f
#endif

// Default minimum distance for new rays, to avoid hitting the surface they
// start on. Rays from SurfaceInteraction::spawn_ray() offset their origin
// instead and use mint = 0.
#define Epsilon 1e-4f

// Positive infinity as a float. MSVC's INFINITY macro is 1e300 * 1e300, which
// nvcc warns about.
HD float infinity() {
#ifdef __CUDA_ARCH__
    return __int_as_float(0x7f800000);
#else
    return std::numeric_limits<float>::infinity();
#endif
}

HD float degToRad(float deg) { return deg * 0.01745329251994329577f; }
HD float radToDeg(float rad) { return rad * 57.2957795130823208768f; }

// Floating-point modulo whose result is always in [0, b).
HD float mod(float a, float b) {
    const float r = fmodf(a, b);
    return (r < 0.0f) ? r + b : r;
}

// -----------------------------------------------------------------------------
// Colour
// -----------------------------------------------------------------------------

// Relative luminance of a linear sRGB colour (Rec. 709 weights).
HD float getLuminance(const Color3f& c) {
    return c.x * 0.212671f + c.y * 0.715160f + c.z * 0.072169f;
}

// Linear RGB to the sRGB transfer curve, for display.
HD float toSRGB(float v) {
    return (v <= 0.0031308f) ? 12.92f * v : 1.055f * powf(v, 1.0f / 2.4f) - 0.055f;
}

HD Color3f toSRGB(const Color3f& c) {
    return Color3f(toSRGB(c.x), toSRGB(c.y), toSRGB(c.z));
}

// -----------------------------------------------------------------------------
// Geometry
// -----------------------------------------------------------------------------

// Given a unit vector a, computes unit vectors b and c so that (a, b, c) is an
// orthonormal basis.
HD void coordinateSystem(const Vector3f& a, Vector3f& b, Vector3f& c) {
    if (fabsf(a.x) > fabsf(a.y)) {
        const float invLen = FAST_RSQRT(a.x * a.x + a.z * a.z);
        c = Vector3f(a.z * invLen, 0.0f, -a.x * invLen);
    } else {
        const float invLen = FAST_RSQRT(a.y * a.y + a.z * a.z);
        c = Vector3f(0.0f, a.z * invLen, -a.y * invLen);
    }
    b = cross(c, a);
}

// Unit direction from spherical angles; theta is measured from +z.
HD Vector3f sphericalDirection(float theta, float phi) {
    float sinTheta, cosTheta, sinPhi, cosPhi;
#ifdef __CUDA_ARCH__
    sincosf(theta, &sinTheta, &cosTheta);
    sincosf(phi, &sinPhi, &cosPhi);
#else
    sinTheta = std::sin(theta);
    cosTheta = std::cos(theta);
    sinPhi   = std::sin(phi);
    cosPhi   = std::cos(phi);
#endif
    return Vector3f(sinTheta * cosPhi, sinTheta * sinPhi, cosTheta);
}

HD float length(const Vector3f& v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

// -----------------------------------------------------------------------------
// Optics
// -----------------------------------------------------------------------------

/**
 * \brief Calculates the unpolarized fresnel reflection coefficient for a
 * dielectric material. Handles incidence from either side (i.e.
 * \code cosThetaI<0 is allowed).
 *
 * \param cosThetaI
 *      Cosine of the angle between the normal and the incident ray
 * \param extIOR
 *      Refractive index of the side that contains the surface normal
 * \param intIOR
 *      Refractive index of the interior
 */
HD float fresnel(float cosThetaI, float extIOR, float intIOR) {
    float etaI = extIOR, etaT = intIOR;

    if (extIOR == intIOR)
        return 0.0f;

    /* Swap the indices of refraction if the interaction starts
       at the inside of the object */
    if (cosThetaI < 0.0f) {
        float temp = etaI;
        etaI = etaT;
        etaT = temp;
        cosThetaI = -cosThetaI;
    }

    /* Using Snell's law, calculate the squared sine of the
       angle between the normal and the transmitted ray */
    float eta = etaI / etaT,
          sinThetaTSqr = eta*eta * (1 - cosThetaI*cosThetaI);

    if (sinThetaTSqr > 1.0f)
        return 1.0f;  /* Total internal reflection! */

    float cosThetaT = sqrtf(1.0f - sinThetaTSqr);

    float Rs = (etaI * cosThetaI - etaT * cosThetaT)
             / (etaI * cosThetaI + etaT * cosThetaT);
    float Rp = (etaT * cosThetaI - etaI * cosThetaT)
             / (etaT * cosThetaI + etaI * cosThetaT);

    return (Rs * Rs + Rp * Rp) / 2.0f;
}

/// Hemispherical average of fresnel() for relative IOR eta (Egan-Hilgeman for eta < 1, d'Eon-Irving otherwise)
HD float fresnelDiffuseReflectance(float eta) {
    float invEta = 1.f / eta;
    if (eta < 1.f) return 0.0636f * invEta + eta * (eta * -1.4399f + 0.7099f) + 0.6681f;
    return 0.919317f + invEta * (-3.4793f + invEta * (6.75335f + invEta * (-7.80989f + invEta * (4.98554f + invEta * -1.36881f))));
}

HD float Sqr(float v) { return v * v; }

/// Unpolarized Fresnel reflectance of a conductor with relative IOR eta + ik (Moeller, Optics, 1988)
HD float fresnelConductor(float cosThetaI, float eta, float k) {
    float cos2 = cosThetaI * cosThetaI, sin2 = 1.f - cos2, sin4 = sin2 * sin2;
    float t1 = eta * eta - k * k - sin2;
    float a2b2 = sqrtf(fmaxf(0.f, t1 * t1 + 4.f * k * k * eta * eta));
    float a = sqrtf(fmaxf(0.f, 0.5f * (a2b2 + t1)));
    float t2 = a2b2 + cos2, t3 = 2.f * cosThetaI * a;
    float Rs = (t2 - t3) / (t2 + t3);
    float t4 = a2b2 * cos2 + sin4, t5 = t3 * sin2;
    float Rp = Rs * (t4 - t5) / (t4 + t5);
    return 0.5f * (Rs + Rp);
}

HD Color3f fresnelConductor(float cosThetaI, const Color3f& eta, const Color3f& k) {
    return Color3f(fresnelConductor(cosThetaI, eta.x, k.x), fresnelConductor(cosThetaI, eta.y, k.y),
                   fresnelConductor(cosThetaI, eta.z, k.z));
}
HD bool IsInf(float v) { return fabsf(v) == infinity(); }
HD float CosTheta(const Vector3f& w) { return w.z; }
HD float Cos2Theta(const Vector3f& w) { return w.z * w.z; }
HD float Tan2Theta(const Vector3f& w) { return (1.f - Cos2Theta(w)) / Cos2Theta(w); }

HD float CosPhi(const Vector3f& w) {
    float sinTheta = sqrtf(fmaxf(0.f, 1.f - Cos2Theta(w)));
    return sinTheta == 0.f ? 1.f : w.x / sinTheta;
}

HD float SinPhi(const Vector3f& w) {
    float sinTheta = sqrtf(fmaxf(0.f, 1.f - Cos2Theta(w)));
    return sinTheta == 0.f ? 0.f : w.y / sinTheta;
}

} // namespace futaba
