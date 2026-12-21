#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"

namespace futaba {

/// Disney principled BSDF. Placeholder: only a diffuse lobe so far, the other parameters are unused
struct Principled {
    Color3f albedo;
    float   metallic;
    float   roughness;
    float   anisotropic;
    float   specTint;
    float   specTrans;
    float   sheen;
    float   sheenTint;
    float   clearcoat;
    float   clearcoatGloss;
    float   eta;

    HD Principled(const Color3f& baseColor, const Material& m)
        : albedo(baseColor), metallic(m.metallic), roughness(m.roughness), anisotropic(m.anisotropic),
          specTint(m.specTint), specTrans(m.specTrans), sheen(m.sheen), sheenTint(m.sheenTint),
          clearcoat(m.clearcoat), clearcoatGloss(m.clearcoatGloss), eta(m.intIOR / m.extIOR) {}

    // Evaluate the BRDF model
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        if(Frame::cos_theta(wo) <= 0 || Frame::cos_theta(bs.wi) <= 0) return 0;

        return albedo * INV_PI;
    }

    // Compute the density of sample() for a pair of directions
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        if(Frame::cos_theta(wo) <= 0 || Frame::cos_theta(bs.wi) <= 0) return 0;
        return Warp::squareToCosineHemispherePdf(bs.wi);
    }

    // Draw a sample from the BRDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        bs.wi = Warp::squareToCosineHemisphere(s2);
        bs.flags = BXDF_DIFFUSE_REFLECTION;
        bs.pdf = pdf(wo, bs);
        bs.value = eval(wo, bs);

        return bs.pdf > 0.f ? albedo : Color3f(0.f);
    }
};

} // namespace futaba
