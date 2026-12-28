#pragma once

#include "types.cuh"
#include "ray.cuh"
#include "sampler.cuh"
#include "phase.cuh"
#include "density_grid.cuh"
#include "majorant_grid.cuh"
#include "blackbody_emission.cuh"
#include "medium_interaction.cuh"

namespace futaba {

// sigma_a and sigma_s are per unit density; the grid gives the density at each point
struct GridMedium {
    Color3f                  sigma_a;
    Color3f                  sigma_s;
    PhaseFunction            phase;
    const DensityGrid&       grid;
    const MajorantGrid&      majorants;
    const BlackbodyEmission& emission;

    HD GridMedium(const Color3f& sigma_a, const Color3f& sigma_s, const PhaseFunction& phase,
                  const DensityGrid& grid, const MajorantGrid& majorants, const BlackbodyEmission& emission)
        : sigma_a(sigma_a), sigma_s(sigma_s), phase(phase), grid(grid), majorants(majorants), emission(emission) {}

    // Advance in block-local coordinates so distant grids retain small free paths.
    HD static float nextDistance(float distance, float majorant, Sampler& sampler) {
        const float step = -log1pf(-sampler.next1D()) / majorant;
        return fmaxf(distance + step, nextafterf(distance, infinity()));
    }

    // Spectral delta tracking (Kutz et al. 2017); emission is added at every tentative collision
    HD bool sample(const Ray& ray, float tMax, Sampler& sampler, MediumInteraction& mi, Color3f& weight,
                   Color3f& emitted) const {
        weight  = Color3f(1.f);
        emitted = Color3f(0.f);
        MajorantIterator blocks = majorantBlocks(ray, tMax);
        MajorantSegment segment;
        while (blocks.next(segment)) {
            const float majorant = segment.majorant;
            if (majorant <= 0.f)
                continue;

            float distance = 0.f;
            while (true) {
                distance = nextDistance(distance, majorant, sampler);
                if (distance >= segment.tMax - segment.tMin)
                    break;
                const float t = segment.tMin + distance;

                const Point3f position = ray.o + ray.d * t;
                const float density = grid.density(position);
                const Color3f scatter_sigma = sigma_s * density;
                const Color3f null_sigma = Color3f(majorant) - (sigma_a + sigma_s) * density;

                if (emission.enabled)
                    emitted = emitted + weight * sigma_a * density * emission.radiance(position) / majorant;

                const float scatter = (scatter_sigma.x + scatter_sigma.y + scatter_sigma.z) / 3.f;
                const float null    = (null_sigma.x + null_sigma.y + null_sigma.z) / 3.f;
                if (scatter + null <= 0.f) {
                    weight = Color3f(0.f);
                    return false;
                }
                const float p_scatter = scatter / (scatter + null);

                if (sampler.next1D() < p_scatter) {
                    weight   = weight * scatter_sigma / (majorant * p_scatter);
                    mi.t     = t;
                    mi.p     = position;
                    mi.wo    = -ray.d;
                    mi.phase = phase;
                    return true;
                }
                weight = weight * null_sigma / (majorant * (1.f - p_scatter));
            }
        }
        return false;
    }

    // Ratio tracking with Russian roulette
    HD Color3f transmittance(const Ray& ray, float tMax, Sampler& sampler) const {
        const Color3f sigma_t = sigma_a + sigma_s;
        Color3f Tr(1.f);

        MajorantIterator blocks = majorantBlocks(ray, tMax);
        MajorantSegment segment;
        while (blocks.next(segment)) {
            const float majorant = segment.majorant;
            if (majorant <= 0.f)
                continue;

            float distance = 0.f;
            while (true) {
                distance = nextDistance(distance, majorant, sampler);
                if (distance >= segment.tMax - segment.tMin)
                    break;
                const float t = segment.tMin + distance;

                const float density = grid.density(ray.o + ray.d * t);
                Tr = Tr * (Color3f(majorant) - sigma_t * density) / majorant;

                if (maxComponent(Tr) < 0.05f) {
                    const float q = 0.75f;
                    if (sampler.next1D() < q)
                        return Color3f(0.f);
                    Tr = Tr / (1.f - q);
                }
            }
        }
        return Tr;
    }

    HD MajorantIterator majorantBlocks(const Ray& ray, float tMax) const {
        const Color3f sigma_t = sigma_a + sigma_s;
        return MajorantIterator(majorants, maxComponent(sigma_t),
                                grid.worldToGrid, grid.resolution, ray.o, ray.d, tMax);
    }
};

} // namespace futaba
