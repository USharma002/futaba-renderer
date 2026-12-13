#pragma once

#include "frame_params.h"
#include "scene_trace.cuh"
#include "albedo.cuh"
#include "ao.cuh"
#include "common.cuh"
#include "depth.cuh"
#include "heatmap.cuh"
#include "normals.cuh"
#include "path.cuh"
#include "volpath.cuh"
#include "phong.cuh"
#include "primitives.cuh"
#include "sampler.cuh"

namespace futaba {

__device__ inline Color3f traceRay(const Ray3f& ray, const FrameParams& p, Sampler& sampler) {
    switch (p.settings.integrator) {
        case IntegratorType::Path:
            return Path(p.settings.maxDepth, p.settings.rrDepth, p.settings.nee).sample(ray, p.scene, sampler);
        case IntegratorType::VolPath:
            return VolPath(p.settings.maxDepth, p.settings.rrDepth, p.settings.nee).sample(ray, p.scene, sampler);
        case IntegratorType::Phong:
            return Phong().sample(ray, p.scene, sampler);
        case IntegratorType::AO:
            return AO().sample(ray, p.scene, sampler);
        case IntegratorType::Albedo:
            return Albedo().sample(ray, p.scene, sampler);
        case IntegratorType::Depth:
            return Depth().sample(ray, p.scene, sampler);
        case IntegratorType::Primitives:
            return Primitives().sample(ray, p.scene, sampler);
        case IntegratorType::Heatmap:
            return Heatmap().sample(ray, p.scene, sampler);
        case IntegratorType::Normals:
        default:
            return Normals().sample(ray, p.scene, sampler);
    }
}

__device__ inline void renderPixel(int x, int y, const FrameParams& p) {
    const int pixel = y * p.width + x;

    Sampler sampler(mixBits(((uint64_t)p.seed << 32) | (uint32_t)pixel));

    // Anti aliasing by jittering inside a pixel (0.5f is middle of pixel)
    const float jx = p.settings.antialiasing ? sampler.next1D() : 0.5f;
    const float jy = p.settings.antialiasing ? sampler.next1D() : 0.5f;

    const float u  = (x + jx) / (float)p.width;
    const float v  = (y + jy) / (float)p.height;

    Point2f lensSample = sampler.next2D();
    const Ray3f ray = p.camera.sampleRay(u, v, lensSample);
    const Color3f radiance = traceRay(ray, p, sampler);

    const Color3f sum = p.accumulation[pixel] + radiance;
    p.accumulation[pixel] = sum;

    // Guides for the denoiser: the first hit's albedo and shading normal (camera space: x right, y up)
    if (p.settings.denoise) {
        SurfaceInteraction si;
        if (p.scene.intersect(ray, ray.mint, ray.maxt, si)) {
            const Normal3f n = si.frame.n;
            p.albedoAccumulation[pixel] = p.albedoAccumulation[pixel] + p.scene.albedo(si);
            p.normalAccumulation[pixel] = p.normalAccumulation[pixel]
                + Color3f(dot(n, p.camera.right), dot(n, p.camera.trueUp), -dot(n, p.camera.forward));
        }
    }
    p.display[pixel] = toDisplayPixel(sum / (float)p.sampleIndex, p.settings.tonemap);
}

} // namespace futaba
