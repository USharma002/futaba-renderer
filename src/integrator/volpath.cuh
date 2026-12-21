#pragma once

#include "bsdf_sample.cuh"
#include "sampler.cuh"
#include "scene.cuh"
#include "emitter.cuh"
#include "path.cuh"
#include "surface_interaction.cuh"
#include <cmath>

namespace futaba {

struct VolPath {
    int max_depth;
    int rr_depth;
    bool nee;

    HD VolPath(int max_d = 5, int rr_d = 5, bool use_nee = true)
        : max_depth(max_d), rr_depth(rr_d), nee(use_nee) {}

    HD static Color3f shadowTransmittance(Ray ray, float dist, int medium,
                                          const Scene& scene, Sampler& sampler) {
        if (!scene.hasPassThrough && medium < 0)
            return Color3f(scene.occluded(ray, dist) ? 0.f : 1.f);

        Color3f tr(1.f);
        for (int i = 0; i < Scene::maxCrossings; ++i) {
            SurfaceInteraction si;
            const bool hit = scene.intersect(ray, ray.mint, dist, si);
            if (hit && !scene.passesThrough(si, sampler))
                return Color3f(0.f);
            if (medium >= 0)
                tr = tr * scene.media[medium].transmittance(ray, hit ? si.t : dist, sampler);
            if (!hit)
                return tr;

            const MediumInterface& mi = scene.instances[si.shape_id].medium;
            if (mi.isMediumTransition())
                medium = dot(ray.d, si.n) < 0.f ? mi.inside : mi.outside;
            ray = si.spawn_ray(ray.d);
            dist -= si.t + dot(ray.o - si.p, ray.d);
            if (dist <= 0.f)
                return tr;
        }
        return Color3f(0.f);
    }

    HD static Color3f directSurface(const Scene& scene, const SurfaceInteraction& si,
                                    const BSDF& bsdf, int medium, Sampler& sampler) {
        const EmitterSample es = scene.sampleLight(si.p, sampler.next1D(), sampler.next2D());
        if (!es.is_valid())
            return Color3f(0.f);

        const MediumInterface& mi = scene.instances[si.shape_id].medium;
        if (mi.isMediumTransition())
            medium = dot(es.wi, si.n) < 0.f ? mi.inside : mi.outside;

        const float w = es.isDelta ? 1.f : mis_weight(es.pdf, bsdf.pdf(si.wo, es.wi));
        const Color3f response = bsdf.eval(si.wo, es.wi) * w;
        const Color3f radiance = es.value / es.pdf;
        const Ray shadow = si.spawn_ray(es.wi);
        const float dist = length(es.p - shadow.o) * (1.f - 1e-3f);
        const Color3f tr = shadowTransmittance(shadow, dist, medium, scene, sampler);
        if (tr.x == 0.f && tr.y == 0.f && tr.z == 0.f)
            return Color3f(0.f);

        return response * (tr * radiance);
    }

    HD int mediumAt(const Point3f& p, const Scene& scene) const
    {
        Ray ray(p, Vector3f(0.f, 1.f, 0.f));
        for (int i = 0; i < Scene::maxCrossings; i++) {
            SurfaceInteraction si;
            if (!scene.intersect(ray, ray.mint, ray.maxt, si))
                return -1;

            const MediumInterface& mi = scene.instances[si.shape_id].medium;
            if (mi.isMediumTransition())
                return dot(ray.d, si.n) > 0.f ? mi.inside : mi.outside;

            ray = si.spawn_ray(ray.d);
        }
        return -1;
    }

    /// Sample the incident radiance along a ray
    HD Color3f sample(const Ray& _ray, const Scene& scene, Sampler& sampler) const
    {
        Color3f f = Color3f(1.0f);  // throughput
        Color3f L = Color3f(0.f);   // radiance
        float ior = 1.0f;           // product of the relative IORs crossed; undoes eta^2 in f for Russian roulette
        Ray ray = _ray;
        int nullHits = 0;           // null boundaries crossed, not counted as bounces

        int current = scene.mediumCount ? mediumAt(ray.o, scene) : -1;

        Point3f prev_p;
        float prev_pdf = 1.0f;
        bool prev_delta = true;

        for (int depth = 0; depth < max_depth; depth++) {
            SurfaceInteraction si;
            const bool hit = scene.intersect(ray, ray.mint, ray.maxt, si);

            if (current != -1) {
                const float t_max = hit ? si.t : INFINITY;
                MediumInteraction mei;
                Color3f weight, emitted;
                const bool scattered = scene.media[current].sample(ray, t_max, sampler, mei, weight, emitted);
                L = L + f * emitted;
                f = f * weight;

                if (scattered) {
                    if (depth + 1 == max_depth)
                        break;

                    const PhaseFunctionSample ps = mei.phase.sample(mei.wo, sampler.next2D());
                    ray = Ray(mei.p, ps.wi, 0.f, INFINITY);

                    if (nee) {
                        const EmitterSample es = scene.sampleLight(mei.p, sampler.next1D(), sampler.next2D());
                        if (es.is_valid()) {
                            const Ray shadow(mei.p, es.wi, 0.f, INFINITY);
                            const float dist = length(es.p - mei.p) * (1.f - 1e-3f);
                            const float w = es.isDelta ? 1.f : mis_weight(es.pdf, mei.phase.pdf(mei.wo, es.wi));
                            const Color3f response = f * w * mei.phase.p(mei.wo, es.wi);
                            const Color3f radiance = es.value / es.pdf;
                            const Color3f tr = shadowTransmittance(shadow, dist, current, scene, sampler);
                            L = L + response * tr * radiance;
                        }
                    }

                    f = f * ps.p / ps.pdf;

                    prev_p = mei.p;
                    prev_pdf = ps.pdf;
                    prev_delta = false;

                    // Russian Roulette, only once the throughput has dropped below 1
                    if (depth >= rr_depth) {
                        float rr_prob = maxComponent(f) / (ior * ior);
                        if (rr_prob < 1.f) {
                            if (rr_prob <= sampler.next1D())
                                break;
                            f = f / rr_prob;
                        }
                    }

                    continue;
                }
            }

            if (!hit) {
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

            const MediumInterface& mi = scene.instances[si.shape_id].medium;
            if (scene.passesThrough(si, sampler)) {
                if (++nullHits > Scene::maxCrossings)
                    break;
                if (mi.isMediumTransition())
                    current = dot(ray.d, si.n) < 0.f ? mi.inside : mi.outside;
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
                L = L + f * directSurface(scene, si, bsdf, current, sampler);

            if (!bs.is_valid())
                break;
            if (mi.isMediumTransition())
                current = dot(bs.wi, si.n) < 0.f ? mi.inside : mi.outside;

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
