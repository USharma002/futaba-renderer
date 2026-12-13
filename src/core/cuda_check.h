#pragma once

#include <cstdio>
#include <cuda_runtime.h>

// Wraps a CUDA runtime call and prints the error with file and line if it fails.
#define CUDA_CHECK(call)                                                   \
    do {                                                                   \
        const cudaError_t err_ = (call);                                   \
        if (err_ != cudaSuccess)                                           \
            std::fprintf(stderr, "CUDA error at %s:%d: %s\n",              \
                         __FILE__, __LINE__, cudaGetErrorString(err_));    \
    } while (0)
