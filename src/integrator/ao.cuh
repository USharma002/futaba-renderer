#pragma once

#include "sampler.cuh"
#include "scene.cuh"
#include "surface_interaction.cuh"

namespace futaba {

struct AO {
    /// Compute the radiance value for a given ray
    HD Color3f sample(const Ray& ray, const Scene& scene,
                      Sampler& sampler) const
    {
        SurfaceInteraction si;
        if(!scene.intersect(ray, ray.mint, ray.maxt, si)){
            return Color3f(0.0f);
        }

        // select a random direction on hemisphere
        Vector3f wi_local = Warp::squareToUniformHemisphere(sampler.next2D());
        Vector3f wi_world = si.to_world(wi_local);

        Ray shadowRay = si.spawn_ray(wi_world);

        // check the visibility in that direction.
        SurfaceInteraction shadowHit;
        if (scene.intersect(shadowRay, shadowRay.mint, shadowRay.maxt, shadowHit)){
            return Color3f(0.0f);
        }

        float cosTheta = Frame::cos_theta(wi_local);
        Color3f L = cosTheta * INV_PI / Warp::squareToUniformHemispherePdf(wi_local);
        return L;
    }
};

} // namespace futaba
