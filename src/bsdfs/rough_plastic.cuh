#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"
#include "microfacet_distribution.cuh"
#include "rough_dielectric.cuh"

#include <algorithm>
#include <execution>
#include <iterator>
#include <numeric>

namespace futaba {

/// Rough plastic: rough dielectric coat over a diffuse base with internal scattering
struct RoughPlastic {
    Color3f diffuse;
    Color3f specular;
    float intIOR;
    float extIOR;
    bool nonlinear;
    MicrofacetDistribution distrib;
    const float* transmittance;
    float internalReflectance;

    HD RoughPlastic() : diffuse(0.5f), specular(1.f), intIOR(1.49f), extIOR(1.000277f), nonlinear(false),
                        transmittance(nullptr), internalReflectance(0.f) {}
    HD RoughPlastic(const Color3f& kd, const Color3f& ks, float intIOR, float extIOR, bool nonlinear,
                    const MicrofacetDistribution& distrib, const float* transmittance, float internalReflectance)
        : diffuse(kd), specular(ks), intIOR(intIOR), extIOR(extIOR), nonlinear(nonlinear), distrib(distrib),
          transmittance(transmittance), internalReflectance(internalReflectance) {}

    /// Evaluate the BRDF model
    HD Color3f eval(const Vector3f& wo, const Vector3f& wi) const {
        float cosO = CosTheta(wo), cosI = CosTheta(wi);
        if (cosO <= 0 || cosI <= 0) return 0;

        Vector3f wh = wi + wo;
        wh = wh / wh.length();
        float F = fresnel(dot(wo, wh), extIOR, intIOR);
        Color3f spec = specular * (F * distrib.D(wh) * distrib.G(wi, wo, wh) / (4.f * cosI * cosO));

        float tO = lookup(cosO), tI = lookup(cosI);
        return spec + base() * (INV_PI * Sqr(extIOR / intIOR) * tO * tI);
    }

    /// Compute the density of sample() for a pair of directions
    HD float pdf(const Vector3f& wo, const Vector3f& wi) const {
        if (CosTheta(wo) <= 0 || CosTheta(wi) <= 0) return 0;

        Vector3f wh = wi + wo;
        wh = wh / wh.length();
        float pS = probSpecular(wo);
        float spec = dot(wi, wh) > 0 ? distrib.pdf(wh) / (4.f * dot(wi, wh)) : 0.f;

        return pS * spec + (1.f - pS) * Warp::squareToCosineHemispherePdf(wi);
    }

    /// Draw a sample from the BRDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        if (CosTheta(wo) <= 0) return 0;

        Point2f s = s2;
        float pS = probSpecular(wo);
        bs.eta = 1;

        if (s.x < pS) {
            s.x /= pS;
            Vector3f wh = distrib.sampleNormal(s);
            bs.wi = wh * (2.f * dot(wo, wh)) - wo;
            bs.flags = BXDF_GLOSSY_REFLECTION;
        } else {
            s.x = (s.x - pS) / (1.f - pS);
            bs.wi = Warp::squareToCosineHemisphere(s);
            bs.flags = BXDF_DIFFUSE_REFLECTION;
        }
        if (CosTheta(bs.wi) <= 0) return 0;

        bs.pdf = pdf(wo, bs.wi);
        if (bs.pdf <= 0) return 0;

        return eval(wo, bs.wi) * CosTheta(bs.wi) / bs.pdf;
    }

    HD Color3f base() const {
        if (nonlinear) return diffuse / (Color3f(1.f) - diffuse * internalReflectance);
        return diffuse / (1.f - internalReflectance);
    }

    HD float lookup(float cosTheta) const {
        float x = clamp(cosTheta, 0.f, 1.f) * (ROUGH_TRANSMITTANCE_RES - 1);
        int i = (int)x;
        if (i > ROUGH_TRANSMITTANCE_RES - 2) i = ROUGH_TRANSMITTANCE_RES - 2;
        return transmittance[i] + (x - i) * (transmittance[i + 1] - transmittance[i]);
    }

    HD float probSpecular(const Vector3f& wo) const {
        float t = lookup(CosTheta(wo));
        float d = (diffuse.x + diffuse.y + diffuse.z) / 3.f, s = (specular.x + specular.y + specular.z) / 3.f;
        float w = s / fmaxf(d + s, 1e-6f);
        float pS = (1.f - t) * w, pD = t * (1.f - w);
        return pS / (pS + pD);
    }
};

/// Fill the roughplastic tables of m: transmittance into the coat and the coat's internal reflectance
inline void precomputeRoughPlastic(Material& m) {
    const int n = 128;
    const float eta = m.intIOR / m.extIOR;
    MicrofacetDistribution distrib(m.distribution, m.alphaU, m.alphaU);

    int rows[ROUGH_TRANSMITTANCE_RES];
    double internalRows[ROUGH_TRANSMITTANCE_RES];
    std::iota(std::begin(rows), std::end(rows), 0);

    std::for_each(std::execution::par, std::begin(rows), std::end(rows), [&](int j) {
        float mu = fmaxf(1e-6f, j / float(ROUGH_TRANSMITTANCE_RES - 1));
        Vector3f wi(sqrtf(1.f - mu * mu), 0.f, mu);
        double T = 0, R = 0;

        for (int a = 0; a < n; ++a) for (int b = 0; b < n; ++b) {
            Vector3f wm = distrib.sampleNormal(Point2f((a + 0.5f) / n, (b + 0.5f) / n));
            float d = dot(wi, wm);
            if (d <= 0 || wm.z <= 0) continue;
            float scale = d / (mu * wm.z);

            Vector3f wt;
            if (RoughDielectric::refract(wi, wm, eta, wt) && wt.z < 0)
                T += (1.f - fresnel(d, 1.f, eta)) * distrib.G(wi, wt, wm) * scale;

            Vector3f wr = wm * (2.f * d) - wi;
            if (wr.z > 0)
                R += fresnel(d, eta, 1.f) * distrib.G(wi, wr, wm) * scale;
        }

        m.roughTransmittance[j] = float(T / (n * n));
        internalRows[j] = R / (n * n) * mu;
    });

    const double internal = std::accumulate(std::begin(internalRows), std::end(internalRows), 0.0);
    m.roughInternalReflectance = float(2.0 * internal / ROUGH_TRANSMITTANCE_RES);
}

} // namespace futaba
