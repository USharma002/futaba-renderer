#pragma once

#include <cstdint>
#include "types.cuh"
#include "distribution.cuh"
#include "light_sample.cuh"

namespace futaba{

// Picks a light with probability proportional to its power
struct PowerLightSampler{
    DiscreteDistribution1D emitterDist;

    HD LightSample sample(float u1) const {
        LightSample ls;

        if (emitterDist.count == 0) return ls;

        float pmf;
        uint32_t emitterId = emitterDist.sample(u1, pmf);
        if (pmf <= 0.f) return ls;

        ls.emitterId = emitterId;
        ls.pmf = pmf;
        return ls;
    }

    HD float pmf(int emitterId) const {
        return emitterDist.pmf(emitterId);
    }
};

}
