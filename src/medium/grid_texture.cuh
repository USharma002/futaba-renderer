#pragma once

#include <cuda_runtime.h>
#include "cuda_check.h"
#include "types.cuh"

namespace futaba {

inline cudaTextureObject_t createGridTexture(const float* values, const Vector3i& resolution,
                                             cudaTextureFilterMode filter) {
    const cudaChannelFormatDesc channel = cudaCreateChannelDesc<float>();
    const cudaExtent extent = make_cudaExtent(resolution.x, resolution.y, resolution.z);
    cudaArray_t array = nullptr;
    CUDA_CHECK(cudaMalloc3DArray(&array, &channel, extent));

    cudaMemcpy3DParms copy = {};
    copy.srcPtr   = make_cudaPitchedPtr((void*)values, resolution.x * sizeof(float), resolution.x, resolution.y);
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
