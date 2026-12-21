#pragma once

#include "types.cuh"
#include "aabb.cuh"

namespace futaba {

struct DensityGrid {
    uint32_t offset = 0;
    Vector3i resolution = Vector3i(0, 0, 0);
    Matrix4f worldToGrid;
    AABB     bounds;
    float    maxDensity = 0.f;
    cudaTextureObject_t texture = 0;

    HD float density(const Point3f& pWorld) const {
#ifdef __CUDA_ARCH__
        const Point3f g = worldToGrid * pWorld;
        return tex3D<float>(texture, g.x, g.y, g.z);
#else
        return 0.f;
#endif
    }
};

} // namespace futaba
