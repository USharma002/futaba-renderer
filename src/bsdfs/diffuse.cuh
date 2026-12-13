#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"

namespace futaba {

/// Diffuse / Lambertian BRDF model
struct Diffuse {
    Color3f albedo;

    HD Diffuse() : albedo(0.5f) {}
    HD Diffuse(const Color3f& a) : albedo(a) {}

    /// Evaluate the BRDF model
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        if(Frame::cos_theta(wo) <= 0 || Frame::cos_theta(bs.wi) <= 0) return 0;

        return albedo * INV_PI;
    }

    /// Compute the density of sample() for a pair of directions
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        if(Frame::cos_theta(wo) <= 0 || Frame::cos_theta(bs.wi) <= 0) return 0;
        return Warp::squareToCosineHemispherePdf(bs.wi);
    }

    /// Draw a sample from the BRDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        bs.wi = Warp::squareToCosineHemisphere(s2);
        bs.flags = BXDF_DIFFUSE_REFLECTION;
        bs.pdf = pdf(wo, bs);
        bs.value = eval(wo, bs);

        return bs.value * Frame::cos_theta(bs.wi)/ bs.pdf;
    }
};

} // namespace futaba
