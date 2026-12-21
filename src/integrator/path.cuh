#pragma once

#include "bsdf_sample.cuh"
#include "sampler.cuh"
#include "scene.cuh"
#include "emitter.cuh"
#include "surface_interaction.cuh"
#include <cmath>

namespace futaba {

HD float mis_weight(float a, float b) {
    return (a + b) > 0.f ? a / (a + b) : 0.f;
}

struct Path {
    int max_depth;
    int rr_depth;
    bool nee;

    HD Path(int max_d = 5, int rr_d = 5, bool use_nee = true)
        : max_depth(max_d), rr_depth(rr_d), nee(use_nee) {}

    HD static bool visible(const Scene& scene, Ray ray, float dist, Sampler& sampler) {
        if (!scene.hasPassThrough)
            return !scene.occluded(ray, dist);

        for (int i = 0; i < Scene::maxCrossings; ++i) {
            SurfaceInteraction hit;
            if (!scene.intersect(ray, ray.mint, dist, hit))
                return true;
            if (!scene.passesThrough(hit, sampler))
                return false;
            ray = hit.spawn_ray(ray.d);
            dist -= hit.t + dot(ray.o - hit.p, ray.d);
            if (dist <= 0.f)
                return true;
        }
        return false;
    }

    HD static Color3f directSurface(const Scene& scene, const SurfaceInteraction& si,
                                    const BSDF& bsdf, Sampler& sampler) {
        const EmitterSample es = scene.sampleLight(si.p, sampler.next1D(), sampler.next2D());
        if (!es.is_valid())
            return Color3f(0.f);

        const float w = es.isDelta ? 1.f : mis_weight(es.pdf, bsdf.pdf(si.wo, es.wi));
        const Color3f contribution = bsdf.eval(si.wo, es.wi) * w * (es.value / es.pdf);
        const Ray shadow = si.spawn_ray(es.wi);
        const float dist = length(es.p - shadow.o) * (1.f - 1e-3f);
        return visible(scene, shadow, dist, sampler) ? contribution : Color3f(0.f);
    }

    /// Sample the incident radiance along a ray
    HD Color3f sample(const Ray& _ray, const Scene& scene,
                      Sampler& sampler) const
    {
        Color3f f = Color3f(1.0f); // throughput
        Color3f L = Color3f(0.f);  // radiance
        float ior = 1.0f;          // product of the relative IORs crossed; undoes eta^2 in f for Russian roulette
        Ray ray = _ray;
        int nullHits = 0;          // null boundaries crossed, not counted as bounces

        Point3f prev_p;
        float prev_pdf = 1.0f;
        bool prev_delta = true;

        for (int depth = 0; depth < max_depth; depth++) {
            SurfaceInteraction si;
            if (!scene.intersect(ray, ray.mint, ray.maxt, si)) {
                if (scene.environmentId >= 0) {
                    si.wo = -ray.d;

                    float mis_bsdf = 1.0f;
                    if (nee && !prev_delta)
                        mis_bsdf = mis_weight(prev_pdf, scene.pdfLight(scene.environmentId, prev_p, si));

                    L = L + f * scene.evalLight(scene.environmentId, si) * mis_bsdf;
                }
                return L;
            }

            const int emId = scene.emitterIdAt(si);
            if (emId >= 0) {
                float w = 1.f;
                if (nee && !prev_delta)
                    w = mis_weight(prev_pdf, scene.pdfLight(emId, prev_p, si));
                L = L + f * scene.evalLight(emId, si) * w;
            }

            if (scene.passesThrough(si, sampler)) {
                if (++nullHits > Scene::maxCrossings)
                    break;
                ray = si.spawn_ray(ray.d);
                --depth;
                continue;
            }

            if (depth + 1 == max_depth)
                break;

            const BSDF bsdf = scene.bsdf(si);
            BSDFSample bs;
            const Color3f weight = bsdf.sample(si.wo, bs, sampler.next2D());
            if (nee && bsdf.flags().isNonSpecular())
                L = L + f * directSurface(scene, si, bsdf, sampler);

            if (!bs.is_valid())
                break;

            f = f * weight;
            ior = ior * bs.eta;

            prev_delta = bs.isSpecular();
            prev_pdf = bs.pdf;
            prev_p = si.p;

            ray = si.spawn_ray(bs.wi);

            if (depth >= rr_depth) {
                float rr_prob = fminf(maxComponent(f) / (ior * ior), 0.95f);
                if (rr_prob <= sampler.next1D())
                    break;
                f = f / rr_prob;
            }
        }

        return L;
    }
};

} // namespace futaba
