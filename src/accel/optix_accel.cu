#include "optix_accel.cuh"
#include "optix_context.h"
#include "cuda_check.h"

#include <optix_function_table_definition.h>
#include <optix_stubs.h>
#include <vector>

namespace futaba {

namespace {

void logCallback(unsigned int level, const char* tag, const char* message, void*) {
    std::fprintf(stderr, "[OptiX %u][%s] %s\n", level, tag, message);
}

} // namespace

OptixDeviceContext optixContext() {
    static OptixDeviceContext context = nullptr;
    if (context == nullptr) {
        CUDA_CHECK(cudaFree(nullptr));
        OPTIX_CHECK(optixInit());
        OptixDeviceContextOptions options = {};
        options.logCallbackFunction = logCallback;
        options.logCallbackLevel    = 2;
        OPTIX_CHECK(optixDeviceContextCreate(0, &options, &context));
    }
    return context;
}

namespace {

// Builds and compacts one acceleration structure. Returns its device memory.
void* buildAccel(const OptixBuildInput& input, OptixTraversableHandle& handle) {
    OptixAccelBuildOptions options = {};
    options.buildFlags = OPTIX_BUILD_FLAG_PREFER_FAST_TRACE | OPTIX_BUILD_FLAG_ALLOW_COMPACTION;
    options.operation  = OPTIX_BUILD_OPERATION_BUILD;

    OptixAccelBufferSizes sizes;
    OPTIX_CHECK(optixAccelComputeMemoryUsage(optixContext(), &options, &input, 1, &sizes));

    CUdeviceptr d_temp = 0, d_output = 0, d_compactedSize = 0;
    CUDA_CHECK(cudaMalloc((void**)&d_temp, sizes.tempSizeInBytes));
    CUDA_CHECK(cudaMalloc((void**)&d_output, sizes.outputSizeInBytes));
    CUDA_CHECK(cudaMalloc((void**)&d_compactedSize, sizeof(size_t)));

    OptixAccelEmitDesc emit = {};
    emit.type   = OPTIX_PROPERTY_TYPE_COMPACTED_SIZE;
    emit.result = d_compactedSize;

    OPTIX_CHECK(optixAccelBuild(optixContext(), 0, &options, &input, 1,
                                d_temp, sizes.tempSizeInBytes,
                                d_output, sizes.outputSizeInBytes,
                                &handle, &emit, 1));

    size_t compactedSize = 0;
    CUDA_CHECK(cudaMemcpy(&compactedSize, (void*)d_compactedSize, sizeof(size_t), cudaMemcpyDeviceToHost));

    if (compactedSize < sizes.outputSizeInBytes) {
        CUdeviceptr d_compacted = 0;
        CUDA_CHECK(cudaMalloc((void**)&d_compacted, compactedSize));
        OPTIX_CHECK(optixAccelCompact(optixContext(), 0, handle, d_compacted, compactedSize, &handle));
        CUDA_CHECK(cudaDeviceSynchronize());
        CUDA_CHECK(cudaFree((void*)d_output));
        d_output = d_compacted;
    }

    CUDA_CHECK(cudaFree((void*)d_temp));
    CUDA_CHECK(cudaFree((void*)d_compactedSize));
    return (void*)d_output;
}

// GAS over a mesh's triangles in object space. Primitive indices are local to the mesh.
void* buildGAS(const Triangle* tris, uint32_t triCount, OptixTraversableHandle& handle) {
    std::vector<float3> vertices(3 * (size_t)triCount);
    for (uint32_t i = 0; i < triCount; ++i) {
        vertices[3 * i + 0] = make_float3(tris[i].p0.x, tris[i].p0.y, tris[i].p0.z);
        vertices[3 * i + 1] = make_float3(tris[i].p1.x, tris[i].p1.y, tris[i].p1.z);
        vertices[3 * i + 2] = make_float3(tris[i].p2.x, tris[i].p2.y, tris[i].p2.z);
    }

    CUdeviceptr d_vertices = 0;
    CUDA_CHECK(cudaMalloc((void**)&d_vertices, vertices.size() * sizeof(float3)));
    CUDA_CHECK(cudaMemcpy((void*)d_vertices, vertices.data(), vertices.size() * sizeof(float3),
                          cudaMemcpyHostToDevice));

    const unsigned int geometryFlags = OPTIX_GEOMETRY_FLAG_DISABLE_ANYHIT;

    OptixBuildInput input = {};
    input.type                              = OPTIX_BUILD_INPUT_TYPE_TRIANGLES;
    input.triangleArray.vertexFormat        = OPTIX_VERTEX_FORMAT_FLOAT3;
    input.triangleArray.vertexStrideInBytes = sizeof(float3);
    input.triangleArray.numVertices         = (unsigned int)vertices.size();
    input.triangleArray.vertexBuffers       = &d_vertices;
    input.triangleArray.flags               = &geometryFlags;
    input.triangleArray.numSbtRecords       = 1;

    void* gas = buildAccel(input, handle);
    CUDA_CHECK(cudaFree((void*)d_vertices));
    return gas;
}

} // namespace

void OptixAccel::build(const Triangle* tris, const Mesh* meshes, uint32_t meshCount,
                       const MeshInstance* instances, uint32_t instanceCount) {
    release();
    if (meshCount == 0 || instanceCount == 0)
        return;

    gasCount = meshCount;
    gas      = new void*[meshCount]();
    std::vector<OptixTraversableHandle> gasHandles(meshCount, 0);
    for (uint32_t m = 0; m < meshCount; ++m) {
        if (meshes[m].triangleCount > 0)
            gas[m] = buildGAS(&tris[meshes[m].triangleStart], meshes[m].triangleCount, gasHandles[m]);
    }

    // instanceId is the index into Scene::instances; toWorld's top three rows are OptiX's 3x4 transform
    std::vector<OptixInstance> optixInstances;
    for (uint32_t i = 0; i < instanceCount; ++i) {
        const OptixTraversableHandle child = gasHandles[instances[i].meshId];
        if (child == 0)
            continue;

        OptixInstance inst = {};
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 4; ++c)
                inst.transform[4 * r + c] = instances[i].toWorld.m[r][c];
        inst.instanceId        = i;
        inst.sbtOffset         = 0;
        inst.visibilityMask    = 255;
        inst.flags             = OPTIX_INSTANCE_FLAG_NONE;
        inst.traversableHandle = child;
        optixInstances.push_back(inst);
    }
    if (optixInstances.empty())
        return;

    CUdeviceptr d_instances = 0;
    const size_t bytes = optixInstances.size() * sizeof(OptixInstance);
    CUDA_CHECK(cudaMalloc((void**)&d_instances, bytes));
    CUDA_CHECK(cudaMemcpy((void*)d_instances, optixInstances.data(), bytes, cudaMemcpyHostToDevice));

    OptixBuildInput input = {};
    input.type                       = OPTIX_BUILD_INPUT_TYPE_INSTANCES;
    input.instanceArray.instances    = d_instances;
    input.instanceArray.numInstances = (unsigned int)optixInstances.size();

    OptixTraversableHandle iasHandle = 0;
    ias    = buildAccel(input, iasHandle);
    handle = iasHandle;
    CUDA_CHECK(cudaFree((void*)d_instances));
}

void OptixAccel::release() {
    if (ias != nullptr)
        cudaFree(ias);
    for (uint32_t m = 0; m < gasCount; ++m)
        if (gas[m] != nullptr)
            cudaFree(gas[m]);
    delete[] gas;
    ias      = nullptr;
    gas      = nullptr;
    gasCount = 0;
    handle   = 0;
}

} // namespace futaba
