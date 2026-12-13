#pragma once

#include "sampler.cuh"
#include "scene.cuh"
#include "surface_interaction.cuh"

namespace futaba {

struct Phong {
    /// Compute the radiance value for a given ray
    HD Color3f sample(const Ray& ray, const Scene& scene,
                      Sampler& sampler) const
    {
        SurfaceInteraction si;
        if(!scene.intersect(ray, ray.mint, ray.maxt, si)){
            return Color3f(0.0f);
        }

        // Which side we see is decided by the geometric normal; the shading
        // normal is then flipped to the same side.
        const float side = dot(si.n, -ray.d) > 0.0f ? 1.0f : -1.0f;
        Vector3f normal = si.frame.n * side;
        Vector3f reflectDir = dot(normal, lightDir) * 2.0f * normal - lightDir;

        Color3f Kd = scene.albedo(si);
        float diffuse = fmaxf(0.0f, dot(normal, lightDir));

        float cosPhi = fmaxf(0.0f, dot(reflectDir, -ray.d));
        float specular = diffuse > 0.0f ? powf(cosPhi, alpha) : 0.0f;

        return Ka * Kd + Kd * diffuse + Ks * specular;

    }

    float Ka = 0.05f;    // Ambient Coefficient
    float Ks = 0.3f;     // Specular coefficient

    float alpha = 16;    // Shininess
    
    Vector3f lightDir = normalize(Vector3f(1.0f, 1.0f, 1.0f)); // light direction
};

} // namespace futaba
