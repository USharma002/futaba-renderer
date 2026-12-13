#include <optix_device.h>
#include "render_pixel.cuh"

extern "C" __constant__ futaba::FrameParams params;

extern "C" __global__ void __raygen__render() {
    const uint3 idx = optixGetLaunchIndex();
    futaba::renderPixel((int)idx.x, (int)idx.y, params);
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
