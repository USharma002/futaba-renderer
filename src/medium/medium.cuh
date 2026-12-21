#pragma once

#include "types.cuh"
#include "ray.cuh"
#include "sampler.cuh"
#include "phase.cuh"
#include "density_grid.cuh"
#include "majorant_grid.cuh"
#include "blackbody_emission.cuh"
#include "medium_interaction.cuh"
#include "homogeneous.cuh"
#include "grid_medium.cuh"

namespace futaba {

enum MediumType {
    MEDIUM_ID_HOMOGENEOUS = 0,
    MEDIUM_ID_GRID        = 1,
};

struct Medium {
    MediumType        type    = MEDIUM_ID_HOMOGENEOUS;
    Color3f           sigma_a = Color3f(0.f);
    Color3f           sigma_s = Color3f(0.f);

    PhaseFunction     phase;
    DensityGrid       grid;
    MajorantGrid      majorants;
    BlackbodyEmission emission;

    // First real scattering before tMax; false if the ray reaches tMax
    HD bool sample(const Ray& ray, float tMax, Sampler& sampler, MediumInteraction& mi, Color3f& weight,
                   Color3f& emitted) const {
        switch (type) {
            case MEDIUM_ID_GRID: {
                GridMedium gridMedium(sigma_a, sigma_s, phase, grid, majorants, emission);
                return gridMedium.sample(ray, tMax, sampler, mi, weight, emitted);
            }
            default: {
                HomogeneousMedium homogeneous(sigma_a, sigma_s, phase);
                emitted = Color3f(0.f);
                return homogeneous.sample(ray, tMax, sampler, mi, weight);
            }
        }
    }

    // Transmittance over [0, tMax]
    HD Color3f transmittance(const Ray& ray, float tMax, Sampler& sampler) const {
        switch (type) {
            case MEDIUM_ID_GRID: {
                GridMedium gridMedium(sigma_a, sigma_s, phase, grid, majorants, emission);
                return gridMedium.transmittance(ray, tMax, sampler);
            }
            default: {
                HomogeneousMedium homogeneous(sigma_a, sigma_s, phase);
                return homogeneous.transmittance(tMax);
            }
        }
    }
};

// Indices into Scene::media; -1 is vacuum
struct MediumInterface {
    int inside  = -1;
    int outside = -1;

    HD bool isMediumTransition() const { return inside != outside; }
};

} // namespace futaba
