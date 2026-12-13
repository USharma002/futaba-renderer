#pragma once

#include "types.cuh"
#include "common.cuh"
#include "frame.cuh"
#include "bsdf_sample.cuh"
#include "material.cuh"

namespace futaba {

/// Thin dielectric sheet: specular reflection or straight pass-through, with internal bounces
struct ThinDielectric {
    Color3f albedo;
    float intIOR;
    float extIOR;

    HD ThinDielectric() : albedo(1.f), intIOR(1.5046f), extIOR(1.000277f) {}
    HD ThinDielectric(const Color3f& tint, float intIOR, float extIOR) : albedo(tint), intIOR(intIOR), extIOR(extIOR) {}

    /// Evaluate the BSDF (delta, so always zero)
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        return Color3f(0.f);
    }

    /// Density of sample() (delta, so always zero)
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        return 0.f;
    }

    /// Draw a sample from the BSDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        float R = fresnel(Frame::abs_cos_theta(wo), extIOR, intIOR);
        R *= 2.f / (1.f + R);

        if (s2.x < R) {
            bs.wi = Frame::reflect(wo);
            bs.pdf = R;
            bs.flags = BXDF_SPECULAR_REFLECTION;
        } else {
            bs.wi = -wo;
            bs.pdf = 1.f - R;
            bs.flags = BXDF_SPECULAR_TRANSMISSION;
        }
        bs.eta = 1;

        return albedo;
    }
};

} // namespace futaba
