#pragma once

#include <cfloat>
#include "types.cuh"
#include "ray.cuh"
#include "sampler.cuh"
#include "phase.cuh"
#include "medium_interaction.cuh"

namespace futaba {

struct HomogeneousMedium {
    Color3f       sigma_a;
    Color3f       sigma_s;
    PhaseFunction phase;

    HD HomogeneousMedium(const Color3f& sigma_a, const Color3f& sigma_s, const PhaseFunction& phase)
        : sigma_a(sigma_a), sigma_s(sigma_s), phase(phase) {}

    // Distance from one channel's extinction; the pdf averages over channels
    HD bool sample(const Ray& ray, float tMax, Sampler& sampler, MediumInteraction& mi, Color3f& weight) const {
        const Color3f sigma_t = sigma_a + sigma_s;
        int channel = int(sampler.next1D() * 3.f);

        if (channel > 2) channel = 2;

        const float tau = -logf(1.f - sampler.next1D());
        const float t = sigma_t[channel] > 0.f ? tau / sigma_t[channel] : infinity();

        if (t < tMax) {
            const Color3f Tr = transmittance(t);
            const Color3f sigma_t_Tr = sigma_t * Tr;
            weight = sigma_s * Tr / ((sigma_t_Tr.x + sigma_t_Tr.y + sigma_t_Tr.z) / 3.f);

            mi.t     = t;
            mi.p     = ray.o + ray.d * t;
            mi.wo    = -ray.d;
            mi.phase = phase;
            return true;
        }

        const Color3f Tr = transmittance(tMax);
        weight = Tr / ((Tr.x + Tr.y + Tr.z) / 3.f);
        return false;
    }

    HD Color3f transmittance(float t) const {
        const Color3f sigma_t = sigma_a + sigma_s;

        // Avoid zero times infinity for transparent channels on a miss.
        t = fminf(t, FLT_MAX);
        return Color3f(expf(-sigma_t.x * t), expf(-sigma_t.y * t), expf(-sigma_t.z * t));
    }
};

} // namespace futaba
