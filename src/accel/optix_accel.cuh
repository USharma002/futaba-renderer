#pragma once

#include <cuda_runtime.h>
#include "common.cuh"
#include "triangle.cuh"
#include "mesh.cuh"
#include "instance.cuh"

namespace futaba {

// OptiX two-level acceleration structure, built on the host: one GAS per mesh in
// object space and an IAS over the instances. Rays are traced against handle (the
// IAS) in scene_trace.cuh.
struct OptixAccel {
    unsigned long long handle   = 0;
    void*              ias      = nullptr;   // device memory holding the IAS
    void**             gas      = nullptr;   // host array: the device memory of each mesh's GAS
    uint32_t           gasCount = 0;

    // vertexPositions and faces are the scene's device arrays; meshes and instances are on the host
    void build(const Point3f* vertexPositions, const Vector3i* faces, const Mesh* meshes, uint32_t meshCount,
               const MeshInstance* instances, uint32_t instanceCount);
    void release();
};

} // namespace futaba
