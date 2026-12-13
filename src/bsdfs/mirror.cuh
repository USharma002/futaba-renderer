#pragma once

#include "types.cuh"
#include "common.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"

namespace futaba {

/// Ideal mirror BRDF
struct Mirror {
    Color3f albedo;

    HD Mirror() : albedo(1.f) {}
    HD Mirror(const Color3f& a) : albedo(a) {}

    /// Evaluate the BRDF model
    HD Color3f eval(const Vector3f& /*wo*/, const BSDFSample& /*bs*/) const {
        return Color3f(0.f);
    }

    /// Compute the density of sample() for a pair of directions
    HD float pdf(const Vector3f& /*wo*/, const BSDFSample& /*bs*/) const {
        return 0.f;
    }

    /// Draw a sample from the BRDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& /*s2*/) const {
        bs.wi = Frame::reflect(wo);
        bs.pdf = 1.0f;
        bs.flags = BXDF_SPECULAR_REFLECTION;
        
        if(Frame::cos_theta(wo) <= 0) bs.pdf = 0.0f;

        return Color3f(albedo);
    }
};

} // namespace futaba
