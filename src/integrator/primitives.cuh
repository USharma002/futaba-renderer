#pragma once

#include "sampler.cuh"
#include "scene.cuh"
#include "surface_interaction.cuh"

namespace futaba {

struct Primitives {
    /// Compute the radiance value for a given ray
    HD Color3f sample(const Ray& ray, const Scene& scene,
                      Sampler& sampler) const
    {
        SurfaceInteraction si;
        if(!scene.intersect(ray, ray.mint, ray.maxt, si)){
            return Color3f(0.0f);
        }

        return idToColor((uint32_t)si.prim_id);
    }

    HD static Color3f idToColor(uint32_t id) {
        id = (id ^ 61u) ^ (id >> 16);   // integer hash (Wang hash)
        id *= 9u;
        id ^= id >> 4;
        id *= 0x27d4eb2du;
        id ^= id >> 15;
        return Color3f((id & 0xFF) / 255.f,
                    ((id >> 8) & 0xFF) / 255.f,
                    ((id >> 16) & 0xFF) / 255.f);
    }
};

} // namespace futaba
