#pragma once

#include "sampler.cuh"
#include "scene.cuh"
#include "surface_interaction.cuh"

namespace futaba {

struct Heatmap {
    float max_visits;

    HD Heatmap(float max_v = 2000.f) : max_visits(max_v) {}

    /// Color the pixel by the software BVH nodes its primary ray visits, on a log scale
    __device__ Color3f sample(const Ray& ray, const Scene& scene,
                              Sampler& sampler) const
    {
        SurfaceInteraction si;
        TraversalStats stats;

        scene.intersectBVH(ray, si, &stats);
        
        return custom_colormap(log1pf((float)stats.nodeVisits) / log1pf(max_visits));
    }

    HD Color3f custom_colormap(float t) const {
        t = clamp(t, 0.f, 1.f);

        if (t < 0.25f) {
            const float u = t / 0.25f;
            return Color3f(0.f, 0.f, u * 0.6f);                        // Black -> Dark Blue
        } else if (t < 0.5f) {
            const float u = (t - 0.25f) / 0.25f;
            return Color3f(u * 0.8f, 0.f, 0.6f + u * 0.4f);            // Dark Blue -> Magenta
        } else if (t < 0.75f) {
            const float u = (t - 0.5f) / 0.25f;
            return Color3f(0.8f + u * 0.2f, u * 0.3f, 1.f - u * 0.2f); // Magenta -> Pink
        } else {
            const float u = (t - 0.75f) / 0.25f;
            return Color3f(1.f, 0.3f + u * 0.7f, 0.8f + u * 0.2f);     // Pink -> White
        }
    }
};

} // namespace futaba