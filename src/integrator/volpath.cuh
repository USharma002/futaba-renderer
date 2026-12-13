#pragma once

#include "bsdf_sample.cuh"
#include "sampler.cuh"
#include "scene.cuh"
#include "emitter.cuh"
#include "surface_interaction.cuh"
#include <cmath>

namespace futaba {

struct VolPath {
    int max_depth;
    int rr_depth;
    bool nee;

    HD VolPath(int max_d = 5, int rr_d = 5, bool use_nee = true)
        : max_depth(max_d), rr_depth(rr_d), nee(use_nee) {}

    HD Color3f evalTransmittance(Ray ray, float dist, int med, const Scene& scene) const
    {
        Color3f Tr(1.0f);

        for (int i = 0; i < 256; i++) {
            SurfaceInteraction si;
            bool hit = scene.intersect(ray, ray.mint, dist, si);
            float t = hit ? si.t : dist;

            if (med != -1) {
                Color3f sigma_t = scene.media[med].sigma_a + scene.media[med].sigma_s;
                Tr = Tr * Color3f(expf(-sigma_t.x * t), expf(-sigma_t.y * t), expf(-sigma_t.z * t));
            }

            // Reached the light
            if (!hit)
                return Tr;

            // Hit a real wall
            if (scene.bsdf(si).type != BSDF_ID_NULL)
                return Color3f(0.f);

            const MediumInterface& mi = scene.instances[si.shape_id].medium;
            if (mi.isMediumTransition())
                med = dot(ray.d, si.n) < 0.f ? mi.inside : mi.outside;

            dist -= si.t;
            ray = si.spawn_ray(ray.d);
        }

        return Color3f(0.f);
    }

    /// Sample the incident radiance along a ray
    HD Color3f sample(const Ray& _ray, const Scene& scene, Sampler& sampler) const
    {
        Color3f f = Color3f(1.0f);  // throughput
        Color3f L = Color3f(0.f);   // radiance
        float ior = 1.0f;           // index of refraction
        Ray ray = _ray;
        int nullHits = 0;           // null boundaries crossed, not counted as bounces

        int current = scene.cameraMedium;

        // Variables saved for calculating mis weights
        Point3f prev_p;
        float prev_pdf = 1.0f;
        bool prev_delta = true;

        for (int depth = 0; depth < max_depth; depth++) {

            // Compute a surface interaction with given ray
            SurfaceInteraction si;

            // check the hit point
            bool hit = scene.intersect(ray, ray.mint, ray.maxt, si);

            // If we are inside a medium, then we need to march the rays
            if (current != -1) {

                // first find how much the ray moves due to transmittance
                Medium medium = scene.media[current];
                Color3f sigmaT = medium.sigma_s + medium.sigma_a;

                // pick one colour channel and move ahead based on its transmittance
                int c = min(int(sampler.next1D() * 3.f), 2);
                float dist = -logf(1.f - sampler.next1D()) / sigmaT[c];
                float t_max = hit ? si.t : INFINITY;

                // if the distance it travels in medium is less than the surface distance, then use medium scatter
                if (dist < t_max) {

                    // any channel could have picked this distance, so the pdf is the average over channels
                    Color3f Tr = Color3f(expf(-sigmaT.x * dist), expf(-sigmaT.y * dist), expf(-sigmaT.z * dist));
                    Color3f sigmaT_Tr = sigmaT * Tr;
                    float distance_pdf = (sigmaT_Tr.x + sigmaT_Tr.y + sigmaT_Tr.z) / 3.f;
                    f = f * medium.sigma_s * Tr / distance_pdf;

                    Vector3f wo_world = -ray.d;

                    // Sample direction from phase function
                    PhaseFunctionSample ps = medium.phase.sample(wo_world, sampler.next2D());

                    // Now, move the ray along the direction and then use sampled direction
                    // A scatter point is not on a surface, so the ray needs no offset
                    Point3f position = ray.o + ray.d * dist;
                    ray = Ray(position, ps.wi, 0.f, INFINITY);

                    // NEE for volume
                    if (nee) {
                        // Sample an emitter
                        EmitterSample es = scene.sampleLight(position, sampler.next1D(), sampler.next2D());
                        Color3f emitterRadiance = Color3f(0.f);

                        // check the visibility
                        const Ray shadowRay = Ray(position, es.wi, 0.f, INFINITY);
                        if (es.is_valid()) {
                            float dist_to_light = length(es.p - shadowRay.o) * (1.f - 1e-3f);
                            Color3f shadowTr = evalTransmittance(shadowRay, dist_to_light, current, scene);
                            emitterRadiance = shadowTr * (es.value / es.pdf);
                        }

                        // phase function value towards the sampled emitter
                        Color3f phase_value_em = medium.phase.p(wo_world, es.wi);

                        // The light direction could also have come from phase sampling, so weight it by
                        // p_light(w_light) / (p_light(w_light) + p_phase(w_light))
                        // p_light is es.pdf, p_phase is phase.pdf towards the light
                        float mis_em = mis_weight(es.pdf, medium.phase.pdf(wo_world, es.wi));

                        L = L + f * mis_em * phase_value_em * emitterRadiance;
                    }

                    // Update throughput
                    f = f * ps.p / ps.pdf;

                    prev_p = position;
                    prev_pdf = ps.pdf;
                    prev_delta = false;

                    // Russian Roulette, only once the throughput has dropped below 1
                    if (depth >= rr_depth) {
                        float rr_prob = fmaxf(f.x, fmaxf(f.y, f.z)) / (ior * ior);
                        if (rr_prob < 1.f) {
                            if (rr_prob <= sampler.next1D())
                                break;
                            f = f / rr_prob;
                        }
                    }

                    continue;
                }

                // otherwise the ray reaches the surface: weight by the chance of getting past every channel
                Color3f Tr = Color3f(expf(-sigmaT.x * t_max), expf(-sigmaT.y * t_max), expf(-sigmaT.z * t_max));
                float distance_pdf = (Tr.x + Tr.y + Tr.z) / 3.f;
                f = f * Tr / distance_pdf;
            }

            // If it missed, then use envmap
            if (!hit) {

                // If miss, add the contribution from envmap if any
                if (scene.environmentId >= 0) {
                    si.wo = -ray.d;

                    // MIS, as for area lights
                    float mis_bsdf = 1.0f;
                    if (nee && !prev_delta)
                        mis_bsdf = mis_weight(prev_pdf, scene.pdfLight(scene.environmentId, prev_p, si));

                    L = L + f * scene.evalLight(scene.environmentId, si) * mis_bsdf;
                }
                return L;
            }

            // Direction emission
            const int emId = scene.emitterIdAt(si);
            Color3f Le = Color3f(0.f);

            if (emId >= 0) {
                float mis_bsdf = 1.0f;

                // p_prev(w) / (p_prev(w) + p_light(w))
                if (nee && !prev_delta) {
                    // The previous vertex (surface or medium) used NEE, so this hit could also have come from it.
                    // p_prev is the pdf of the direction sampled there (bsdf or phase), saved in prev_pdf
                    // p_light is the pdf of sampling this point on the emitter from the previous vertex

                    // pdf if this emitter was sampled from last vertex
                    float p_light_w_bsdf = scene.pdfLight(emId, prev_p, si);

                    mis_bsdf = mis_weight(prev_pdf, p_light_w_bsdf);
                }

                Le = f * scene.evalLight(emId, si) * mis_bsdf;
            }

            // Get the BSDF of the current surface
            const BSDF bsdf = scene.bsdf(si);

            // BSDF sampling
            BSDFSample bs;
            Color3f weight = bsdf.sample(si.wo, bs, sampler.next2D());

            const MediumInterface& mi = scene.instances[si.shape_id].medium;
            if (mi.isMediumTransition())
                current = dot(bs.wi, si.n) < 0.f ? mi.inside : mi.outside;

            // If it is a NULL bsdf, skip through it (at most 256 times!)
            if (bsdf.type == BSDF_ID_NULL && nullHits++ < 256) {
                ray = si.spawn_ray(ray.d);
                --depth;
                continue;
            }

            // Direct Light Sampling
            Color3f L_dir = Color3f(0.f);

            // If NEE is enabled and bsdf flag is not specular
            if (nee && bsdf.flags().isNonSpecular()) {
                // sample and emitter
                EmitterSample es = scene.sampleLight(si.p, sampler.next1D(), sampler.next2D());
                Color3f emitterRadiance = Color3f(0.f);

                // check the visibility
                const Ray shadowRay = si.spawn_ray(es.wi);
                if (es.is_valid()) {
                    int shadow_med = current;
                    if (mi.isMediumTransition())
                        shadow_med = dot(es.wi, si.n) < 0.f ? mi.inside : mi.outside;

                    float dist_to_light = length(es.p - shadowRay.o) * (1.f - 1e-3f);
                    Color3f Tr = evalTransmittance(shadowRay, dist_to_light, shadow_med, scene);
                    emitterRadiance = Tr * (es.value / es.pdf);
                }

                // add contribution of current emitter to bsdf
                Color3f bsdf_value_em = bsdf.eval(si.wo, es.wi);

                // The light direction could also have come from bsdf sampling, so weight it by
                // p_light(w_light) / (p_light(w_light) + p_bsdf(w_light))
                // p_light is es.pdf, p_bsdf is bsdf.pdf towards the light
                float mis_em = mis_weight(es.pdf, bsdf.pdf(si.wo, es.wi));

                L_dir = f * bsdf_value_em * mis_em * emitterRadiance;
            }

            // Update loop variables based on current interaction
            L = L + Le + L_dir;
            f = f * weight;
            ior = ior * bs.eta;

            // Information about the current vertex needed by the next iteration
            prev_delta = bs.isSpecular();
            prev_pdf = bs.pdf;
            prev_p = si.p;

            if (!bs.is_valid())
                break;

            ray = si.spawn_ray(bs.wi);

            // Russian Roulette Stopping criterion
            if (depth >= rr_depth) {
                float rr_prob = fminf(fmaxf(f.x, fmaxf(f.y, f.z)) / (ior * ior), 0.95f);
                if (rr_prob <= sampler.next1D())
                    break;
                f = f / rr_prob;
            }
        }

        return L;
    }
};

} // namespace futaba
