#pragma once

#include <algorithm>
#include <vector>
#include "common.cuh"
#include "grid_texture.cuh"

namespace futaba {

struct MajorantGrid {
    static constexpr int blockSize = 16;

    Vector3i blockCount = Vector3i(0, 0, 0);
    cudaTextureObject_t texture = 0;

    HD float blockMax(int x, int y, int z) const {
#ifdef __CUDA_ARCH__
        return tex3D<float>(texture, x + 0.5f, y + 0.5f, z + 0.5f);
#else
        return 0.f;
#endif
    }
};

struct MajorantSegment {
    float tMin;
    float tMax;
    float majorant;
};

struct MajorantIterator {
    const MajorantGrid* grid = nullptr;
    float    sigmaTMax = 0.f;

    Vector3i block;
    Vector3i step;
    Vector3f tNext;
    Vector3f tDelta;

    float    t    = 0.f;
    float    tEnd = 0.f;

    HD MajorantIterator(const MajorantGrid& majorants, float sigmaTMaxPerDensity, const Matrix4f& worldToGrid,
                        const Vector3i& resolution, const Point3f& origin, const Vector3f& direction, float tMax)
        : grid(&majorants), sigmaTMax(sigmaTMaxPerDensity)
    {
        const Point3f  o = worldToGrid * origin;
        const Vector3f d = worldToGrid * direction;

        t    = 0.f;
        tEnd = tMax;
        for (int axis = 0; axis < 3; ++axis) {
            // A parallel ray on a slab face would otherwise form 0 * infinity.
            if (d[axis] == 0.f) {
                if (o[axis] < 0.f || o[axis] > resolution[axis]) {
                    tEnd = 0.f;
                    return;
                }
                continue;
            }
            const float invD = 1.f / d[axis];
            float tNear = (0.f - o[axis]) * invD;
            float tFar  = ((float)resolution[axis] - o[axis]) * invD;
            if (tNear > tFar) {
                const float swap = tNear;
                tNear = tFar;
                tFar  = swap;
            }
            t    = fmaxf(t, tNear);
            tEnd = fminf(tEnd, tFar);
        }
        if (t >= tEnd)
            return;

        const float size = (float)MajorantGrid::blockSize;
        for (int axis = 0; axis < 3; ++axis) {
            const float entry = o[axis] + d[axis] * t;
            int b = (int)floorf(entry / size);
            b = b < 0 ? 0 : (b >= majorants.blockCount[axis] ? majorants.blockCount[axis] - 1 : b);
            block[axis] = b;

            if (d[axis] > 0.f) {
                step[axis]   = 1;
                tNext[axis]  = ((b + 1) * size - o[axis]) / d[axis];
                tDelta[axis] = size / d[axis];
            }
            else if (d[axis] < 0.f) {
                step[axis]   = -1;
                tNext[axis]  = (b * size - o[axis]) / d[axis];
                tDelta[axis] = -size / d[axis];
            }
            else {
                step[axis]   = 0;
                tNext[axis]  = infinity();
                tDelta[axis] = infinity();
            }
        }
    }

    HD bool next(MajorantSegment& segment) {
        if (t >= tEnd)
            return false;

        int axis = 0;
        if (tNext.y < tNext[axis]) axis = 1;
        if (tNext.z < tNext[axis]) axis = 2;

        const float exit = fminf(tNext[axis], tEnd);
        segment.tMin     = t;
        segment.tMax     = exit;
        segment.majorant = sigmaTMax * grid->blockMax(block.x, block.y, block.z);

        t = exit;
        block[axis] += step[axis];
        tNext[axis] += tDelta[axis];
        if (block[axis] < 0 || block[axis] >= grid->blockCount[axis])
            t = tEnd;
        return true;
    }
};

// asHalf: the voxels are stored as half floats, so the maxima are rounded the same way
inline MajorantGrid createMajorantGrid(const float* voxels, const Vector3i& resolution, bool asHalf) {
    const int size = MajorantGrid::blockSize;
    MajorantGrid grid;
    grid.blockCount = Vector3i((resolution.x + size - 1) / size, (resolution.y + size - 1) / size,
                               (resolution.z + size - 1) / size);

    std::vector<float> maxima((size_t)grid.blockCount.x * grid.blockCount.y * grid.blockCount.z, 0.f);
    for (int bz = 0; bz < grid.blockCount.z; ++bz)
        for (int by = 0; by < grid.blockCount.y; ++by)
            for (int bx = 0; bx < grid.blockCount.x; ++bx) {

                const int x0 = std::max(bx * size - 1, 0), x1 = std::min((bx + 1) * size, resolution.x - 1);
                const int y0 = std::max(by * size - 1, 0), y1 = std::min((by + 1) * size, resolution.y - 1);
                const int z0 = std::max(bz * size - 1, 0), z1 = std::min((bz + 1) * size, resolution.z - 1);

                float largest = 0.f;

                for (int z = z0; z <= z1; ++z)
                    for (int y = y0; y <= y1; ++y)
                        for (int x = x0; x <= x1; ++x)
                            largest = std::max(largest, voxels[((size_t)z * resolution.y + y) * resolution.x + x]);
                maxima[((size_t)bz * grid.blockCount.y + by) * grid.blockCount.x + bx] =
                    asHalf ? __half2float(__float2half(largest)) : largest;
            }

    grid.texture = createGridTexture(maxima.data(), grid.blockCount, cudaFilterModePoint);
    return grid;
}

} // namespace futaba
