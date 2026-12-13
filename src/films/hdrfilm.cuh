#pragma once

#include "types.cuh"
#include <cuda_runtime.h>

namespace futaba {
class Bitmap;

class HDRFilm {
public:
    int width, height;
    Color3f* d_pixels; // Pointer to GPU (Device) memory
    Color3f* d_albedo; // Sums of the first hit's albedo, a guide for the denoiser
    Color3f* d_normal; // Sums of the first hit's shading normal in camera space, a guide for the denoiser
    int sampleCount;   // How many frames we have accumulated

    HDRFilm(int width, int height) : width(width), height(height), sampleCount(0) {
        // Allocate memory on the GPU
        cudaMalloc(&d_pixels, width * height * sizeof(Color3f));
        cudaMalloc(&d_albedo, width * height * sizeof(Color3f));
        cudaMalloc(&d_normal, width * height * sizeof(Color3f));
        clear();
    }

    ~HDRFilm() {
        cudaFree(d_pixels);
        cudaFree(d_albedo);
        cudaFree(d_normal);
    }

    // Wipes the film clean (e.g., when the camera moves)
    void clear() {
        // Instantly sets all GPU memory to 0
        cudaMemset(d_pixels, 0, width * height * sizeof(Color3f));
        cudaMemset(d_albedo, 0, width * height * sizeof(Color3f));
        cudaMemset(d_normal, 0, width * height * sizeof(Color3f));
        sampleCount = 0;
    }

    // Copies GPU pixels to a CPU Bitmap, dividing by sampleCount
    Bitmap* toBitmap() const;
};

} // namespace futaba