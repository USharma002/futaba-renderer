#pragma once

#include "types.cuh"
#include "frame.cuh"
#include "bsdf_sample.cuh"

namespace futaba {

/// Null BSDF: light passes straight through (index-matched boundary of a medium)
struct NullBSDF {
    HD NullBSDF() {}

    /// Evaluate the BSDF (delta, so always zero)
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        return Color3f(0.f);
    }

    /// Density of sample() (delta, so always zero)
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        return 0.f;
    }

    /// Continue in the same direction
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        bs.wi = -wo;
        bs.pdf = 1;
        bs.eta = 1;
        bs.flags = BXDF_SPECULAR_TRANSMISSION;
        return Color3f(1.f);
    }
};

} // namespace futaba
