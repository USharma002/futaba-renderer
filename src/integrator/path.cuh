#pragma once

#include "bsdf_sample.cuh"
#include "sampler.cuh"
#include "scene.cuh"
#include "emitter.cuh"
#include "surface_interaction.cuh"
#include <cmath>

namespace futaba {

/// MIS with balance heuristic
HD float mis_weight(float a, float b) {
    return (a + b) > 0.f ? a / (a + b) : 0.f;
}

/// Path tracer with MIS + NEE
struct Path {
    int max_depth;
    int rr_depth;
    bool nee;

    HD Path(int max_d = 5, int rr_d = 5, bool use_nee = true)
        : max_depth(max_d), rr_depth(rr_d), nee(use_nee) {}

    /// Is the first dist of the ray clear? Masked and null surfaces can let it through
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

    /// Sample the incident radiance along a ray
    HD Color3f sample(const Ray& _ray, const Scene& scene,
                      Sampler& sampler) const
    {
        // --------------------- Configure loop state ----------------------

        Color3f f = Color3f(1.0f); // Path throughput weight
        Color3f L = Color3f(0.f);  // Radiance accumulator
        float ior = 1.0f;          // Product of the relative IORs crossed
        Ray ray = _ray;
        int nullHits = 0;          // Null and masked surfaces crossed

        // Variables caching information from the previous bounce
        Point3f prev_p;
        Normal3f prev_n;
        float prev_bsdf_pdf = 1.0f;
        bool prev_bsdf_delta = true;

        for (int depth = 0; depth < max_depth; depth++) {
            // Compute a surface interaction with given ray
            SurfaceInteraction si;
            if (!scene.intersect(ray, ray.mint, ray.maxt, si)) {

                // ------------------- Environment emission --------------------

                if (scene.environmentId >= 0) {
                    si.wo = -ray.d;

                    // Compute MIS weight for the BSDF sample from previous bounce
                    float mis_bsdf = 1.0f;
                    if (nee && !prev_bsdf_delta)
                        mis_bsdf = mis_weight(prev_bsdf_pdf, scene.pdfLight(scene.environmentId, prev_p, prev_n, si));

                    L = L + f * scene.evalLight(scene.environmentId, si) * mis_bsdf;
                }
                return L;
            }

            // ---------------------- Direct emission ----------------------

            const int emId = scene.emitterIdAt(si);
            if (emId >= 0) {
                // Compute MIS weight for the BSDF sample from previous bounce
                float mis_bsdf = 1.0f;
                if (nee && !prev_bsdf_delta) {
                    // Probability that NEE at the previous vertex would have picked this point
                    float p_light_w_bsdf = scene.pdfLight(emId, prev_p, prev_n, si);
                    mis_bsdf = mis_weight(prev_bsdf_pdf, p_light_w_bsdf);
                }

                L = L + f * scene.evalLight(emId, si) * mis_bsdf;
            }

            // ----------------- Null and masked surfaces ------------------

            // Continue straight through, without counting a bounce
            if (scene.passesThrough(si, sampler)) {
                if (++nullHits > Scene::maxCrossings)
                    break;
                ray = si.spawn_ray(ray.d);
                --depth;
                continue;
            }

            // Should we continue tracing to reach one more vertex?
            if (depth + 1 == max_depth)
                break;

            // ----------------------- BSDF sampling -----------------------

            const BSDF bsdf = scene.bsdf(si);

            BSDFSample bs;
            const Color3f weight = bsdf.sample(si.wo, bs, sampler.next2D());

            // ---------------------- Emitter sampling ---------------------

            Color3f L_dir = Color3f(0.f);

            // Is emitter sampling even possible on the current vertex?
            if (nee && bsdf.flags().isNonSpecular()) {
                // If so, randomly sample an emitter
                const EmitterSample es = scene.sampleLight(si.p, bsdf.frame.n, sampler.next1D(), sampler.next2D());

                if (es.is_valid()) {
                    Color3f emitterRadiance = es.value / es.pdf;

                    // Evaluate BSDF * cos(theta)
                    Color3f bsdf_value_em = bsdf.eval(si.wo, es.wi);

                    // Compute MIS weight; a BSDF sample can never hit a delta light
                    float mis_em = es.isDelta ? 1.f : mis_weight(es.pdf, bsdf.pdf(si.wo, es.wi));

                    L_dir = f * bsdf_value_em * mis_em * emitterRadiance;

                    // Trace a shadow ray that stops just before the light
                    const Ray shadowRay = si.spawn_ray(es.wi);
                    const float dist = length(es.p - shadowRay.o) * (1.f - ShadowEpsilon);
                    if (maxComponent(L_dir) > 0.f && !visible(scene, shadowRay, dist, sampler))
                        L_dir = Color3f(0.f);
                }
            }
            L = L + L_dir;

            // Stop if BSDF sampling failed
            if (!bs.is_valid())
                break;

            // ---- Update loop variables based on current interaction -----

            f = f * weight;
            ior = ior * bs.eta;

            // Information about the current vertex needed by the next iteration
            prev_bsdf_delta = bs.isSpecular();
            prev_bsdf_pdf = bs.pdf;
            prev_p = si.p;
            prev_n = bsdf.frame.n;

            ray = si.spawn_ray(bs.wi);

            // -------------------- Stopping criterion ---------------------

            // Russian roulette, only further along the path since this introduces variance.
            // Cancels out ior^2 to obtain unitless throughput and always stops at least 5%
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
