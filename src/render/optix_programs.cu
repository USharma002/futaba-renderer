#include <optix_device.h>
#include "render_pixel.cuh"

extern "C" __constant__ futaba::FrameParams params;

extern "C" __global__ void __raygen__path() {
    const uint3 idx = optixGetLaunchIndex();
    futaba::renderPixel<futaba::Raygen::Path>(idx.x, idx.y, params);
}

extern "C" __global__ void __raygen__volpath() {
    const uint3 idx = optixGetLaunchIndex();
    futaba::renderPixel<futaba::Raygen::VolPath>(idx.x, idx.y, params);
}

extern "C" __global__ void __raygen__diagnostic() {
    const uint3 idx = optixGetLaunchIndex();
    futaba::renderPixel<futaba::Raygen::Diagnostic>(idx.x, idx.y, params);
}

extern "C" __global__ void __closesthit__triangle() {
    const float2 b = optixGetTriangleBarycentrics();
    optixSetPayload_0(optixGetPrimitiveIndex());
    optixSetPayload_1(__float_as_uint(optixGetRayTmax()));
    optixSetPayload_2(__float_as_uint(b.x));
    optixSetPayload_3(__float_as_uint(b.y));
    optixSetPayload_4(optixGetInstanceId());
}

extern "C" __global__ void __miss__none() {
    optixSetPayload_0(0xffffffffu);
}
