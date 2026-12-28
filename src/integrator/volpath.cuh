#pragma once

#include "bsdf_sample.cuh"
#include "sampler.cuh"
#include "scene.cuh"
#include "emitter.cuh"
#include "path.cuh"
#include "surface_interaction.cuh"
#include <cmath>

namespace futaba {

/// Volumetric path tracer with MIS + NEE
struct VolPath {
    int max_depth;
    int rr_depth;
    bool nee;

    HD VolPath(int max_d = 5, int rr_d = 5, bool use_nee = true)
        : max_depth(max_d), rr_depth(rr_d), nee(use_nee) {}

    /// Fraction of light that survives the first dist of the ray, starting inside medium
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

    /// Medium that contains p, -1 for none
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
        // --------------------- Configure loop state ----------------------

        Color3f f = Color3f(1.0f);  // Path throughput weight
        Color3f L = Color3f(0.f);   // Radiance accumulator
        float ior = 1.0f;           // Product of the relative IORs crossed
        Ray ray = _ray;
        int nullHits = 0;           // Null and masked surfaces crossed

        // Medium the ray is currently inside, -1 for none
        int current = scene.mediumCount ? mediumAt(ray.o, scene) : -1;

        // Variables caching information from the previous bounce (surface or medium)
        Point3f prev_p;
        Normal3f prev_n;
        float prev_pdf = 1.0f;
        bool prev_delta = true;

        for (int depth = 0; depth < max_depth; depth++) {
            // Compute a surface interaction with given ray
            SurfaceInteraction si;
            const bool hit = scene.intersect(ray, ray.mint, ray.maxt, si);

            if (current != -1) {

                // ---------------------- Medium sampling ----------------------

                // Does the ray scatter in the medium before it reaches the surface?
                const float t_max = hit ? si.t : infinity();
                MediumInteraction mei;
                Color3f weight, emitted;
                const bool scattered = scene.media[current].sample(ray, t_max, sampler, mei, weight, emitted);
                L = L + f * emitted;
                f = f * weight;

                if (scattered) {
                    // Should we continue tracing to reach one more vertex?
                    if (depth + 1 == max_depth)
                        break;

                    // ------------------ Phase function sampling ------------------

                    const PhaseFunctionSample ps = mei.phase.sample(mei.wo, sampler.next2D());

                    // ----------------- Emitter sampling (medium) -----------------

                    Color3f L_dir = Color3f(0.f);

                    if (nee) {
                        // Randomly sample an emitter
                        const EmitterSample es = scene.sampleLight(mei.p, Normal3f(0.f), sampler.next1D(), sampler.next2D());

                        if (es.is_valid()) {
                            Color3f emitterRadiance = es.value / es.pdf;

                            // Evaluate the phase function, which has no cos(theta)
                            Color3f phase_value_em = mei.phase.p(mei.wo, es.wi);

                            // Compute MIS weight; a phase function sample can never hit a delta light
                            float mis_em = es.isDelta ? 1.f : mis_weight(es.pdf, mei.phase.pdf(mei.wo, es.wi));

                            L_dir = f * phase_value_em * mis_em * emitterRadiance;

                            // Trace a shadow ray that stops just before the light
                            const Ray shadowRay = Ray(mei.p, es.wi, 0.f, infinity());
                            const float dist = length(es.p - shadowRay.o) * (1.f - ShadowEpsilon);
                            L_dir = L_dir * shadowTransmittance(shadowRay, dist, current, scene, sampler);
                        }
                    }
                    L = L + L_dir;

                    // ---- Update loop variables based on current interaction -----

                    f = f * ps.p / ps.pdf;

                    // Information about the current vertex needed by the next iteration
                    prev_delta = false;
                    prev_pdf = ps.pdf;
                    prev_p = mei.p;
                    prev_n = Normal3f(0.f);

                    // A scattering point is not on a surface, so the ray needs no offset
                    ray = Ray(mei.p, ps.wi, 0.f, infinity());

                    // -------------------- Stopping criterion ---------------------

                    // Russian roulette, only once the throughput has dropped below 1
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

                // ------------------- Environment emission --------------------

                if (scene.environmentId >= 0) {
                    si.wo = -ray.d;

                    // Compute MIS weight for the BSDF or phase function sample from previous bounce
                    float mis_bsdf = 1.0f;
                    if (nee && !prev_delta)
                        mis_bsdf = mis_weight(prev_pdf, scene.pdfLight(scene.environmentId, prev_p, prev_n, si));

                    L = L + f * scene.evalLight(scene.environmentId, si) * mis_bsdf;
                }
                return L;
            }

            // ---------------------- Direct emission ----------------------

            const int emId = scene.emitterIdAt(si);
            if (emId >= 0) {
                // Compute MIS weight for the BSDF or phase function sample from previous bounce
                float mis_bsdf = 1.0f;
                if (nee && !prev_delta) {
                    // Probability that NEE at the previous vertex would have picked this point
                    float p_light_w_bsdf = scene.pdfLight(emId, prev_p, prev_n, si);
                    mis_bsdf = mis_weight(prev_pdf, p_light_w_bsdf);
                }

                L = L + f * scene.evalLight(emId, si) * mis_bsdf;
            }

            // ----------------- Null and masked surfaces ------------------

            // Media on the two sides of the surface
            const MediumInterface& mi = scene.instances[si.shape_id].medium;

            // Continue straight through into the medium behind, without counting a bounce
            if (scene.passesThrough(si, sampler)) {
                if (++nullHits > Scene::maxCrossings)
                    break;
                if (mi.isMediumTransition())
                    current = dot(ray.d, si.n) < 0.f ? mi.inside : mi.outside;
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

            // ----------------- Emitter sampling (surface) ----------------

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

                    // Medium on the side of the surface that faces the light
                    int shadow_medium = current;
                    if (mi.isMediumTransition())
                        shadow_medium = dot(es.wi, si.n) < 0.f ? mi.inside : mi.outside;

                    // Trace a shadow ray that stops just before the light
                    const Ray shadowRay = si.spawn_ray(es.wi);
                    const float dist = length(es.p - shadowRay.o) * (1.f - ShadowEpsilon);
                    if (maxComponent(L_dir) > 0.f)
                        L_dir = L_dir * shadowTransmittance(shadowRay, dist, shadow_medium, scene, sampler);
                }
            }
            L = L + L_dir;

            // Stop if BSDF sampling failed
            if (!bs.is_valid())
                break;

            // ---- Update loop variables based on current interaction -----

            f = f * weight;
            ior = ior * bs.eta;

            // Medium on the side of the surface that the path continues into
            if (mi.isMediumTransition())
                current = dot(bs.wi, si.n) < 0.f ? mi.inside : mi.outside;

            // Information about the current vertex needed by the next iteration
            prev_delta = bs.isSpecular();
            prev_pdf = bs.pdf;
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
