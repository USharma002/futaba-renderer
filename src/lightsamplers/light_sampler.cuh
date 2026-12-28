#pragma once

#include "types.cuh"
#include "common.cuh"

#include "uniform.cuh"
#include "power.cuh"
#include "light_bvh.cuh"

namespace futaba{

enum struct LightSamplerType : int {
    Uniform       = 0,
    Power         = 1,
    BVH           = 2,
};

struct LightSampler {
    LightSamplerType    type = LightSamplerType::Power;
    UniformLightSampler uniform;
    PowerLightSampler   power;
    BVHLightSampler     bvh;

    // True if sample() also picks the triangle of an area light
    HD bool choosesTriangle() const { return type == LightSamplerType::BVH; }

    // n is the shading normal at ref, zero inside a medium
    HD LightSample sample(const Point3f& ref, const Normal3f& n, float u) const {
        switch (type) {
            case LightSamplerType::Uniform: return uniform.sample(u);
            case LightSamplerType::BVH:     return bvh.sample(ref, n, u);
            case LightSamplerType::Power:
            default:                        return power.sample(u);
        }
    }

    HD float pmf(const Point3f& ref, const Normal3f& n, int emitterId, int triangleId) const {
        switch (type) {
            case LightSamplerType::Uniform: return uniform.pmf();
            case LightSamplerType::BVH:     return bvh.pmf(ref, n, emitterId, triangleId);
            case LightSamplerType::Power:
            default:                        return power.pmf(emitterId);
        }
    }
};

}
