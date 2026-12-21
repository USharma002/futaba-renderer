#pragma once

#include "types.cuh"
#include "common.cuh"

#include "uniform_sampler.cuh"
#include "power_sampler.cuh"

namespace futaba{

enum struct LightSamplerType : int {
    Uniform       = 0,
    Power         = 1,
};

struct LightSampler {
    LightSamplerType    type = LightSamplerType::Power;
    UniformLightSampler uniform;
    PowerLightSampler   power;

    HD LightSample sample(float u) const {
        switch (type) {
            case LightSamplerType::Uniform: return uniform.sample(u);
            case LightSamplerType::Power:
            default:                        return power.sample(u);
        }
    }

    HD float pmf(int emitterId) const {
        switch (type) {
            case LightSamplerType::Uniform: return uniform.pmf();
            case LightSamplerType::Power:
            default:                        return power.pmf(emitterId);
        }
    }
};

}
