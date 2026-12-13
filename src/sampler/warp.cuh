#pragma once

#include "types.cuh"
#include "common.cuh"
#include <cmath>

namespace futaba {

/// A collection of useful warping functions for importance sampling
struct Warp {

    // Uniformly sample a point on the unit disk centered at the origin
    HD static Point2f squareToUniformDisk(const Point2f& sample) {
        float u = sample.x;
        float v = sample.y;

        float x = sqrt(v) * cos(2 * M_PI * u);
        float y = sqrt(v) * sin(2 * M_PI * u);
        return Point2f(x, y);
    }

    // Probability density of squareToUniformDisk()
    HD static float squareToUniformDiskPdf(const Point2f& p) {
        if (p.x * p.x + p.y * p.y > 1) return 0;
        return INV_PI;
    }

    HD static float transformTent(float t){
        if(t <= 0.5) return -1 + sqrt(2.0f * t);
        return 1 - sqrt(2.0f - 2.0f*t);
    }

    // Sample a 2D tent distribution
    HD static Point2f squareToTent(const Point2f& sample) {
        float u = Warp::transformTent(sample.x);
        float v = Warp::transformTent(sample.y) ;

        return Point2f(u, v);
    }

    // Probability density of squareToTent()
    HD static float squareToTentPdf(const Point2f& p) {
        return (1 - abs(p.x)) * (1 - abs(p.y));
    }

    // Uniformly sample a vector on the unit sphere with respect to solid angles
    HD static Vector3f squareToUniformSphere(const Point2f& sample) {
        float theta = 2 * M_PI * sample.x;
        float z = 2 * sample.y - 1;
        float r = sqrt(1 - z * z);

        return Vector3f(
            r * cos(theta),
            r * sin(theta),
            z
        );
    }

    // Probability density of squareToUniformSphere()
    HD static float squareToUniformSpherePdf(const Vector3f& v) {
        if(v.length() > 1) return 0;
        return INV_FOURPI;
    }

    // Uniformly sample a vector on the unit hemisphere around the pole (0,0,1) with respect to solid angles
    HD static Vector3f squareToUniformHemisphere(const Point2f& sample) {
        Vector3f v = Warp::squareToUniformSphere(sample);

        if(v.z < 0 ) v = Vector3f(v.x, v.y, -v.z);
        return v;
    }

    // Probability density of squareToUniformHemisphere()
    HD static float squareToUniformHemispherePdf(const Vector3f& v) {
        if (v.z < 0) return 0.0f;
        return INV_TWOPI;
    }

    // Uniformly sample a vector on the unit hemisphere around the pole (0,0,1) with respect to projected solid angles
    HD static Vector3f squareToCosineHemisphere(const Point2f& sample) {
        float phi = 2 * M_PI * sample.x;

        return Vector3f(
            sqrt(sample.y) * cos(phi),
            sqrt(sample.y) * sin(phi),
            sqrt(1 - sample.y)
        );
    }

    // Probability density of cosine squareToCosineHemisphere()
    HD static float squareToCosineHemispherePdf(const Vector3f& v) {
        if (v.z < 0) return 0.0f;
        return INV_PI * v.z;
    }

    // Warp a uniformly distributed square sample to a Beckmann distribution * cosine for the given 'alpha' parameter
    HD static Vector3f squareToBeckmann(const Point2f& sample, float alpha) {
        return squareToBeckmann(sample, alpha, alpha);
    }

    // Anisotropic: alphaU along the tangent (x), alphaV along the bitangent (y)
    HD static Vector3f squareToBeckmann(const Point2f& sample, float alphaU, float alphaV) {
        float r = sqrtf(-logf(1.f - sample.y));
        float phi = 2.f * M_PI * sample.x;
        Vector3f m(-alphaU * r * cosf(phi), -alphaV * r * sinf(phi), 1.f);
        return m / m.length();
    }

    // Probability density of squareToBeckmann()
    HD static float squareToBeckmannPdf(const Vector3f& m, float alpha) {
        return squareToBeckmannPdf(m, alpha, alpha);
    }

    HD static float squareToBeckmannPdf(const Vector3f& m, float alphaU, float alphaV) {
        float tan2Theta = Tan2Theta(m);
        if (IsInf(tan2Theta) || CosTheta(m) <= 0.f) return 0.f;
        float e = tan2Theta * (Sqr(CosPhi(m) / alphaU) + Sqr(SinPhi(m) / alphaV));
        return expf(-e) / (M_PI * alphaU * alphaV * Cos2Theta(m) * CosTheta(m));
    }

    // Warp a uniformly distributed square sample to a GGX distribution * cosine for the given 'alpha' parameter
    HD static Vector3f squareToGGX(const Point2f& sample, float alpha) {
        return squareToGGX(sample, alpha, alpha);
    }

    // Anisotropic: alphaU along the tangent (x), alphaV along the bitangent (y)
    HD static Vector3f squareToGGX(const Point2f& sample, float alphaU, float alphaV) {
        float r = sqrtf(sample.y / (1.f - sample.y));
        float phi = 2.f * M_PI * sample.x;
        Vector3f m(-alphaU * r * cosf(phi), -alphaV * r * sinf(phi), 1.f);
        return m / m.length();
    }

    // Probability density of squareToGGX()
    HD static float squareToGGXPdf(const Vector3f& m, float alpha) {
        return squareToGGXPdf(m, alpha, alpha);
    }

    HD static float squareToGGXPdf(const Vector3f& m, float alphaU, float alphaV) {
        float tan2Theta = Tan2Theta(m);
        if (IsInf(tan2Theta) || CosTheta(m) <= 0.f) return 0.f;
        float e = tan2Theta * (Sqr(CosPhi(m) / alphaU) + Sqr(SinPhi(m) / alphaV));
        return 1.f / (M_PI * alphaU * alphaV * Cos2Theta(m) * CosTheta(m) * Sqr(1.f + e));
    }
};

} // namespace futaba
