#pragma once

#include <cstdio>
#include <optix.h>

namespace futaba {

// The process-wide OptiX context, created on first use.
OptixDeviceContext optixContext();

} // namespace futaba

#define OPTIX_CHECK(call)                                                          \
    do {                                                                           \
        const OptixResult result_ = (call);                                        \
        if (result_ != OPTIX_SUCCESS)                                              \
            std::fprintf(stderr, "OptiX error at %s:%d: %s\n", __FILE__, __LINE__, \
                         optixGetErrorName(result_));                              \
    } while (0)
