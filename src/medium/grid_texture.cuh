#pragma once

#include <algorithm>
#include <vector>
#include <cuda_fp16.h>
#include <cuda_runtime.h>
#include "cuda_check.h"
#include "types.cuh"

namespace futaba {

inline float largestVoxel(const float* values, const Vector3i& resolution) {
    const size_t count = (size_t)resolution.x * resolution.y * resolution.z;
    return count == 0 ? 0.f : *std::max_element(values, values + count);
}

// Whether a grid keeps its precision as half floats, judged by its largest value
inline bool fitsHalf(float largest) {
    return largest >= 1e-4f && largest <= 65504.f;
}

inline cudaTextureObject_t createGridTexture(const float* values, const Vector3i& resolution,
                                             cudaTextureFilterMode filter, bool asHalf = false) {
    const cudaExtent extent = make_cudaExtent(resolution.x, resolution.y, resolution.z);
    const size_t valueSize  = asHalf ? sizeof(__half) : sizeof(float);
    const void*  source     = values;

    std::vector<__half> halfValues;
    if (asHalf) {
        halfValues.resize((size_t)resolution.x * resolution.y * resolution.z);
        for (size_t i = 0; i < halfValues.size(); ++i)
            halfValues[i] = __float2half(values[i]);
        source = halfValues.data();
    }

    const cudaChannelFormatDesc channel = asHalf ? cudaCreateChannelDescHalf() : cudaCreateChannelDesc<float>();
    cudaArray_t array = nullptr;
    CUDA_CHECK(cudaMalloc3DArray(&array, &channel, extent));

    cudaMemcpy3DParms copy = {};
    copy.srcPtr   = make_cudaPitchedPtr((void*)source, resolution.x * valueSize, resolution.x, resolution.y);
    copy.dstArray = array;
    copy.extent   = extent;
    copy.kind     = cudaMemcpyHostToDevice;
    CUDA_CHECK(cudaMemcpy3D(&copy));

    cudaResourceDesc resource = {};
    resource.resType         = cudaResourceTypeArray;
    resource.res.array.array = array;

    cudaTextureDesc description = {};
    description.addressMode[0]   = cudaAddressModeBorder;
    description.addressMode[1]   = cudaAddressModeBorder;
    description.addressMode[2]   = cudaAddressModeBorder;
    description.filterMode       = filter;
    description.readMode         = cudaReadModeElementType;
    description.normalizedCoords = 0;

    cudaTextureObject_t texture = 0;
    CUDA_CHECK(cudaCreateTextureObject(&texture, &resource, &description, nullptr));
    return texture;
}

inline void releaseGridTexture(cudaTextureObject_t texture) {
    if (texture == 0)
        return;
    cudaResourceDesc resource = {};
    CUDA_CHECK(cudaGetTextureObjectResourceDesc(&resource, texture));
    CUDA_CHECK(cudaDestroyTextureObject(texture));
    CUDA_CHECK(cudaFreeArray(resource.res.array.array));
}

} // namespace futaba
