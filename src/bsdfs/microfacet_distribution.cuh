#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "material.cuh"

namespace futaba {

/// Beckmann or GGX distribution of microfacet normals, shared by the rough BSDFs
struct MicrofacetDistribution {
    MicrofacetType type = MICROFACET_BECKMANN;
    float alphaU = 0.1f;
    float alphaV = 0.1f;

    HD MicrofacetDistribution() {}
    HD MicrofacetDistribution(MicrofacetType type, float alphaU, float alphaV)
        : type(type), alphaU(fmaxf(alphaU, 1e-3f)), alphaV(fmaxf(alphaV, 1e-3f)) {}

    /// Density of sampleNormal() per unit solid angle, D(wh) * cos(theta_h)
    HD float pdf(const Vector3f& wh) const {
        if (type == MICROFACET_GGX) return Warp::squareToGGXPdf(wh, alphaU, alphaV);
        return Warp::squareToBeckmannPdf(wh, alphaU, alphaV);
    }

    /// Sample a normal with density pdf()
    HD Vector3f sampleNormal(const Point2f& sample) const {
        if (type == MICROFACET_GGX) return Warp::squareToGGX(sample, alphaU, alphaV);
        return Warp::squareToBeckmann(sample, alphaU, alphaV);
    }

    /// Normal distribution D(wh), normalized so that its projected area integrates to one
    HD float D(const Vector3f& wh) const {
        if (CosTheta(wh) <= 0.f) return 0.f;
        return pdf(wh) / CosTheta(wh);
    }

    HD float G1(const Vector3f& wv, const Vector3f& wh) const {
        if (dot(wv, wh) / CosTheta(wv) <= 0.f) return 0.f;
        float tan2Theta = Tan2Theta(wv);
        if (tan2Theta == 0.f) return 1.f;
        float alpha = sqrtf(Sqr(CosPhi(wv) * alphaU) + Sqr(SinPhi(wv) * alphaV));

        if (type == MICROFACET_GGX) return 2.f / (1.f + sqrtf(1.f + Sqr(alpha) * tan2Theta));

        float b = 1.f / (alpha * sqrtf(tan2Theta));
        if (b < 1.6f) return (3.535f * b + 2.181f * b * b) / (1.f + 2.276f * b + 2.577f * b * b);
        return 1.f;
    }

    HD float G(const Vector3f& wi, const Vector3f& wo, const Vector3f& wh) const {
        return G1(wi, wh) * G1(wo, wh);
    }
};

} // namespace futaba
