#pragma once

#include <cstdint>
#include "types.cuh"
#include "light_sample.cuh"

namespace futaba{

// Picks every light with the same probability
struct UniformLightSampler{
    uint32_t emitter_count;

    HD UniformLightSampler() : emitter_count(0) {}
    HD UniformLightSampler(uint32_t emitter_count) : emitter_count(emitter_count) {}

    HD LightSample sample(float u1) const {
        LightSample ls;

        if (emitter_count == 0) return ls;

        uint32_t emitterId = emitter_count * u1;

        ls.emitterId = emitterId;
        ls.pmf = pmf();
        return ls;
    }

    HD float pmf() const {
        return 1.f / emitter_count;
    }
};

}
