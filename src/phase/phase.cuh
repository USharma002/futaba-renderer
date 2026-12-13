#pragma once

#include "types.cuh"
#include "phase_sample.cuh"
#include "isotropic.cuh"
#include "hg.cuh"

namespace futaba {

enum PhaseType {
    PHASE_ID_ISOTROPIC = 0,
    PHASE_ID_HG        = 1,
};

struct PhaseFunction {
    PhaseType type = PHASE_ID_ISOTROPIC;
    Color3f   g    = Color3f(0.f);

    HD Color3f p(const Vector3f& wo, const Vector3f& wi) const {
        switch (type) {
            case PHASE_ID_HG: {
                HGPhaseFunction hg(g);
                return hg.p(wo, wi);
            }
            default: {
                IsotropicPhaseFunction isotropic;
                return isotropic.p(wo, wi);
            }
        }
    }

    HD PhaseFunctionSample sample(const Vector3f& wo, const Point2f& u) const {
        switch (type) {
            case PHASE_ID_HG: {
                HGPhaseFunction hg(g);
                return hg.sample(wo, u);
            }
            default: {
                IsotropicPhaseFunction isotropic;
                return isotropic.sample(wo, u);
            }
        }
    }

    HD float pdf(const Vector3f& wo, const Vector3f& wi) const {
        switch (type) {
            case PHASE_ID_HG: {
                HGPhaseFunction hg(g);
                return hg.pdf(wo, wi);
            }
            default: {
                IsotropicPhaseFunction isotropic;
                return isotropic.pdf(wo, wi);
            }
        }
    }
};

} // namespace futaba
