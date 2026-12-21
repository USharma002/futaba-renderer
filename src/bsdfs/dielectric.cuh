#pragma once

#include "types.cuh"
#include "common.cuh"
#include "frame.cuh"
#include "bsdf_sample.cuh"
#include "material.cuh"

namespace futaba {

/// Ideal dielectric BSDF
struct Dielectric {
    Color3f albedo;
    float   intIOR;
    float   extIOR;

    HD Dielectric() : albedo(1.f), intIOR(1.5f), extIOR(1.f) {}
    HD Dielectric(const Color3f& tint, float intIOR, float extIOR) : albedo(tint), intIOR(intIOR), extIOR(extIOR) {}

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
        float cosO = Frame::cos_theta(wo);
        float F = fresnel(cosO, extIOR, intIOR);

        if(s2.x < F){
            bs.wi = Frame::reflect(wo);
            bs.pdf = F;
            bs.eta = 1;
            bs.flags = BXDF_SPECULAR_REFLECTION;
        }else{
            float eta = cosO > 0 ? extIOR / intIOR : intIOR / extIOR;
            if (!Frame::refract(wo, eta, bs.wi))
                return Color3f(0.f);
            bs.pdf = 1 - F;
            bs.eta = eta;
            bs.flags = BXDF_SPECULAR_TRANSMISSION;
            return albedo * eta * eta;
        }

        return albedo;
    }
};

} // namespace futaba
