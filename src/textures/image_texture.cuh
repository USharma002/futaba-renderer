#pragma once

#include <cstdint>
#include <vector>
#include <cuda_fp16.h>
#include <cuda_runtime.h>
#include "cuda_check.h"
#include "texture.cuh"

namespace futaba {

// Uploads the image's pixels. HDR images are stored as half floats, grey ones as one 8-bit
// channel, the others as 8-bit RGBA.
inline cudaArray_t createImageArray(const Texture& image, const uint32_t* texels) {
    const uint32_t* pixels = texels + image.offset;
    cudaArray_t array = nullptr;

    if (image.format == TexelFormat::RGB9E5) {
        const size_t pixelCount = (size_t)image.width * image.height;
        std::vector<__half> halfPixels(4 * pixelCount);
        for (size_t i = 0; i < pixelCount; ++i) {
            const Color3f color = decodeTexel(pixels[i], image.format);
            halfPixels[4 * i]     = __float2half(color.x);
            halfPixels[4 * i + 1] = __float2half(color.y);
            halfPixels[4 * i + 2] = __float2half(color.z);
        }

        const cudaChannelFormatDesc channel = cudaCreateChannelDescHalf4();
        const size_t rowBytes = image.width * 4 * sizeof(__half);
        CUDA_CHECK(cudaMallocArray(&array, &channel, image.width, image.height));
        CUDA_CHECK(cudaMemcpy2DToArray(array, 0, 0, halfPixels.data(), rowBytes, rowBytes, image.height,
                                       cudaMemcpyHostToDevice));
        return array;
    }

    if (image.format == TexelFormat::Grey8) {
        const size_t pixelCount = (size_t)image.width * image.height;
        std::vector<unsigned char> greyPixels(pixelCount);
        for (size_t i = 0; i < pixelCount; ++i)
            greyPixels[i] = (unsigned char)(pixels[i] & 255u);

        const cudaChannelFormatDesc channel = cudaCreateChannelDesc<unsigned char>();
        CUDA_CHECK(cudaMallocArray(&array, &channel, image.width, image.height));
        CUDA_CHECK(cudaMemcpy2DToArray(array, 0, 0, greyPixels.data(), image.width, image.width, image.height,
                                       cudaMemcpyHostToDevice));
        return array;
    }

    const cudaChannelFormatDesc channel = cudaCreateChannelDesc<uchar4>();
    const size_t rowBytes = image.width * sizeof(uchar4);
    CUDA_CHECK(cudaMallocArray(&array, &channel, image.width, image.height));
    CUDA_CHECK(cudaMemcpy2DToArray(array, 0, 0, pixels, rowBytes, rowBytes, image.height, cudaMemcpyHostToDevice));
    return array;
}

inline cudaTextureAddressMode addressMode(WrapMode wrap) {
    switch (wrap) {
        case WrapMode::Mirror: return cudaAddressModeMirror;
        case WrapMode::Clamp:  return cudaAddressModeClamp;
        default:               return cudaAddressModeWrap;
    }
}

inline cudaTextureObject_t createImageTexture(const Texture& image, cudaArray_t array) {
    cudaResourceDesc resource = {};
    resource.resType         = cudaResourceTypeArray;
    resource.res.array.array = array;

    cudaTextureDesc description = {};
    description.addressMode[0]   = addressMode(image.wrap);
    description.addressMode[1]   = addressMode(image.wrap);
    description.filterMode       = image.bilinear ? cudaFilterModeLinear : cudaFilterModePoint;
    description.readMode         = image.format == TexelFormat::RGB9E5 ? cudaReadModeElementType
                                                                       : cudaReadModeNormalizedFloat;
    description.sRGB             = image.format == TexelFormat::SRGB8;
    description.normalizedCoords = 1;

    cudaTextureObject_t texture = 0;
    CUDA_CHECK(cudaCreateTextureObject(&texture, &resource, &description, nullptr));
    return texture;
}

} // namespace futaba
