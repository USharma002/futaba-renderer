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

    /// Sample the incident radiance along a ray
    HD Color3f sample(const Ray& _ray, const Scene& scene,
                      Sampler& sampler) const
    {
        Color3f f = Color3f(1.0f); // throughput
        Color3f L = Color3f(0.f);  // radiance
        float ior = 1.0f;          // product of the relative IORs crossed; undoes eta^2 in f for Russian roulette
        Ray ray = _ray;
        int nullHits = 0;          // null boundaries crossed, not counted as bounces

        // Variables saved for calculating mis weights
        SurfaceInteraction prev_si;
        float prev_bsdf_pdf = 1.0f;
        bool prev_bsdf_delta = true;

        for(int depth = 0; depth < max_depth; depth++){

            // Compute a surface interaction with given ray
            SurfaceInteraction si;
            if(!scene.intersect(ray, ray.mint, ray.maxt, si)){

                // If miss, add the contribution from envmap if any
                if (scene.environmentId >= 0) {
                    si.wo = -ray.d;

                    // MIS, as for area lights
                    float mis_bsdf = 1.0f;
                    if (nee && !prev_bsdf_delta)
                        mis_bsdf = mis_weight(prev_bsdf_pdf, scene.pdfLight(scene.environmentId, prev_si.p, si));

                    L = L + f * scene.evalLight(scene.environmentId, si) * mis_bsdf;
                }
                return L;
            }

            // Direct emission
            const int emId = scene.emitterIdAt(si);
            Color3f Le = Color3f(0.f);

            if(emId >= 0){
                float mis_bsdf = 1.0f;
                // p_bsdf(w_bsdf) / (p_bsdf(w_bsdf) + p_light(w_bsdf))
                if (nee && !prev_bsdf_delta){
                    // If we used NEE in previous bounce and current bounce of bsdf is at emitter,
                    // we have to find the probability of getting current bounce using p_light (evaluate)
                    // we have to find the probability of getting current bounce using bsdf in last bounce (prev_bsdf_pdf)
                    // then mix them

                    // pdf if this emitter was sampled from last vertex
                    float p_light_w_bsdf = scene.pdfLight(emId, prev_si.p, si);

                    mis_bsdf = mis_weight(prev_bsdf_pdf, p_light_w_bsdf);
                }

                Le = f * scene.evalLight(emId, si) * mis_bsdf;
            }

            // Get the BSDF of the current surface
            const BSDF bsdf = scene.bsdf(si);

            // If it is a NULL bsdf, skip through it (at most 64 times!)
            if (bsdf.type == BSDF_ID_NULL && nullHits++ < 64) {
                ray = si.spawn_ray(ray.d);
                --depth;
                continue;
            }

            // BSDF sampling
            BSDFSample bs;
            Color3f weight = bsdf.sample(si.wo, bs, sampler.next2D());

            // Direct Light Sampling
            Color3f L_dir = Color3f(0.f);

            // If NEE is enabled and bsdf flag is not specular
            if (nee && bsdf.flags().isNonSpecular()){
                // sample an emitter
                EmitterSample es = scene.sampleLight(si.p, sampler.next1D(), sampler.next2D());

                Color3f emitterRadiance = Color3f(0.f);

                // check the visibility
                const Ray shadowRay = si.spawn_ray(es.wi);
                if (es.is_valid() && !scene.occluded(shadowRay, length(es.p - shadowRay.o) * (1 - 1e-3f))){
                    emitterRadiance = es.value / es.pdf;
                }

                // add contribution of current emitter to bsdf
                Color3f bsdf_value_em  = bsdf.eval(si.wo, es.wi);

                // If we use NEE now, then this means
                // we have to find the probability of getting the direction using p_light (which is in es.pdf)
                // and have to find the probability of getting the direction using bsdf (bsdf.pdf on light dir)
                // p_light(w_light) / (p_light(w_light) + p_bsdf(w_light))
                float mis_em = es.isDelta ? 1.f : mis_weight(es.pdf, bsdf.pdf(si.wo, es.wi));

                L_dir = f * bsdf_value_em  * mis_em * emitterRadiance;
            }

            // Update loop variables based on current interaction
            L = L + Le + L_dir;
            f = f * weight;
            ior = ior * bs.eta;

            // Information about the current vertex needed by the next iteration
            prev_bsdf_delta = bs.isSpecular();
            prev_bsdf_pdf = bs.pdf;
            prev_si = si;

            if(!bs.is_valid()) break;

            ray = si.spawn_ray(bs.wi);

            // Russian Roulette Stopping criterion
            if(depth >= rr_depth){
                float rr_prob = fminf(fmaxf(f.x, fmaxf(f.y, f.z)) / (ior * ior), 0.95f);
                if( rr_prob <= sampler.next1D()) break;
                f = f / rr_prob;
            }
        }

        return L;
    }
};

} // namespace futaba
