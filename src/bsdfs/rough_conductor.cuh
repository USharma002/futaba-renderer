#pragma once

#include "types.cuh"
#include "common.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"
#include "microfacet_distribution.cuh"

namespace futaba {

/// Rough conductor BRDF (Walter et al. 2007)
struct RoughConductor {
    Color3f eta;
    Color3f k;
    Color3f specular;
    MicrofacetDistribution distrib;

    HD RoughConductor() : eta(0.f), k(1.f), specular(1.f) {}
    HD RoughConductor(const Color3f& eta, const Color3f& k, const Color3f& specular, const MicrofacetDistribution& distrib)
        : eta(eta), k(k), specular(specular), distrib(distrib) {}

    /// Evaluate the BRDF model
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        float cosO = Frame::cos_theta(wo), cosI = Frame::cos_theta(bs.wi);
        if (cosO <= 0 || cosI <= 0) return 0;

        Vector3f wh = bs.wi + wo;
        wh = wh / wh.length();
        Color3f F = fresnelConductor(dot(wo, wh), eta, k);

        return specular * F * (distrib.D(wh) * distrib.G(bs.wi, wo, wh) / (4.f * cosI * cosO));
    }

    /// Compute the density of sample() for a pair of directions
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        if (Frame::cos_theta(wo) <= 0 || Frame::cos_theta(bs.wi) <= 0) return 0;

        Vector3f wh = bs.wi + wo;
        wh = wh / wh.length();
        if (dot(wo, wh) <= 0 || dot(bs.wi, wh) <= 0) return 0;

        return distrib.pdf(wh) / (4.f * dot(bs.wi, wh));
    }

    /// Draw a sample from the BRDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        if (Frame::cos_theta(wo) <= 0) return 0;

        Vector3f wh = distrib.sampleNormal(s2);
        bs.wi = wh * (2.f * dot(wo, wh)) - wo;
        bs.eta = 1;
        bs.flags = BXDF_GLOSSY_REFLECTION;
        if (Frame::cos_theta(bs.wi) <= 0) return 0;

        bs.pdf = pdf(wo, bs);
        bs.value = eval(wo, bs);
        if (bs.pdf <= 0) return 0;

        return bs.value * Frame::cos_theta(bs.wi) / bs.pdf;
    }
};

} // namespace futaba
