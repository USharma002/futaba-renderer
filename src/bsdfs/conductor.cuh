#pragma once

#include "types.cuh"
#include "common.cuh"
#include "frame.cuh"
#include "bsdf_sample.cuh"
#include "material.cuh"

namespace futaba {

// Smooth conductor with complex IOR eta + ik
struct Conductor {
    Color3f eta;
    Color3f k;
    Color3f specular;

    HD Conductor() : eta(0.f), k(1.f), specular(1.f) {}
    HD Conductor(const Color3f& eta, const Color3f& k, const Color3f& specular) : eta(eta), k(k), specular(specular) {}

    // Evaluate the BRDF (delta, so always zero)
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        return Color3f(0.f);
    }

    // Density of sample() (delta, so always zero)
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        return 0.f;
    }

    /// Draw a sample from the BRDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        float cosO = Frame::cos_theta(wo);
        if (cosO <= 0) return 0;

        bs.wi = Frame::reflect(wo);
        bs.pdf = 1;
        bs.eta = 1;
        bs.flags = BXDF_SPECULAR_REFLECTION;

        return specular * fresnelConductor(cosO, eta, k);
    }
};

} // namespace futaba
