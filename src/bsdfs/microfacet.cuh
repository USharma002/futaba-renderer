#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"
#include "microfacet_distribution.cuh"

namespace futaba {

/// Microfacet / Lambertian BRDF model
struct Microfacet {
    Color3f albedo;
    float intIOR;
    float extIOR;
    MicrofacetDistribution distrib;

    HD Microfacet() : albedo(0.5f), intIOR(1.5046f), extIOR(1.000277f) {}
    HD Microfacet(const Color3f& a, float intIOR, float extIOR, const MicrofacetDistribution& distrib)
        : albedo(a), intIOR(intIOR), extIOR(extIOR), distrib(distrib) {}

    /// Evaluate the BRDF model
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        if(Frame::cos_theta(wo) <= 0 || Frame::cos_theta(bs.wi) <= 0) return 0;

        Vector3f wh = bs.wi + wo;
        wh = wh / length(wh);
        float ks = 1.f - fmaxf(albedo.x, fmaxf(albedo.y, albedo.z));
        float F = fresnel(dot(wh, bs.wi), extIOR, intIOR);
        float denom = 4.f * Frame::cos_theta(bs.wi) * Frame::cos_theta(wo);

        return albedo * INV_PI + Color3f(ks * distrib.D(wh) * F * distrib.G(bs.wi, wo, wh) / denom);
    }

    /// Compute the density of sample() for a pair of directions
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        if(Frame::cos_theta(wo) <= 0 || Frame::cos_theta(bs.wi) <= 0) return 0;

        Vector3f wh = bs.wi + wo;
        wh = wh / length(wh);
        float ks = 1.f - fmaxf(albedo.x, fmaxf(albedo.y, albedo.z));
        float spec = distrib.pdf(wh) / (4.f * dot(wh, bs.wi));

        return ks * spec + (1.f - ks) * Warp::squareToCosineHemispherePdf(bs.wi);
    }

    /// Draw a sample from the BRDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        float ks = 1.f - fmaxf(albedo.x, fmaxf(albedo.y, albedo.z));
        Point2f s = s2;

        if (s.x < ks) {
            s.x /= ks;
            Vector3f wh = distrib.sampleNormal(s);
            bs.wi = wh * (2.f * dot(wo, wh)) - wo;
            bs.flags = BXDF_GLOSSY_REFLECTION;
        } else {
            s.x = (s.x - ks) / (1.f - ks);
            bs.wi = Warp::squareToCosineHemisphere(s);
            bs.flags = BXDF_DIFFUSE_REFLECTION;
        }

        if (Frame::cos_theta(bs.wi) <= 0) return 0;

        bs.pdf = pdf(wo, bs);
        bs.value = eval(wo, bs);
        if (bs.pdf <= 0) return 0;

        return bs.value * Frame::cos_theta(bs.wi) / bs.pdf;
    }
};

} // namespace futaba
