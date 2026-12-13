#pragma once

#include "sampler.cuh"
#include "scene.cuh"
#include "surface_interaction.cuh"

namespace futaba {

struct Albedo {
    /// Compute the radiance value for a given ray
    HD Color3f sample(const Ray& ray, const Scene& scene,
                      Sampler& sampler) const
    {
        SurfaceInteraction si;
        if(!scene.intersect(ray, ray.mint, ray.maxt, si)){
            return Color3f(0.0f);
        }
        return scene.albedo(si);

    }
};

} // namespace futaba
