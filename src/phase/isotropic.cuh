#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "phase_sample.cuh"

namespace futaba {

struct IsotropicPhaseFunction {
    HD Color3f p(const Vector3f& /*wo*/, const Vector3f& /*wi*/) const {
        return Color3f(INV_FOURPI);
    }

    HD PhaseFunctionSample sample(const Vector3f& /*wo*/, const Point2f& u) const {
        return PhaseFunctionSample{ Color3f(INV_FOURPI), Warp::squareToUniformSphere(u), INV_FOURPI };
    }

    HD float pdf(const Vector3f& /*wo*/, const Vector3f& /*wi*/) const {
        return INV_FOURPI;
    }
};

} // namespace futaba
