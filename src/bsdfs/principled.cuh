#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"
#include "microfacet_distribution.cuh"
#include "rough_dielectric.cuh"


namespace futaba {

struct LobeProbs { float glass, diffuse, clearcoat, metal; };

/// Disney principled BSDF. Placeholder: only a diffuse lobe so far, the other parameters are unused
struct Principled {
    Color3f baseColor;
    float   metallic;
    float   roughness;
    float   anisotropic;
    float   specTint;
    float   specTrans;
    float   sheen;
    float   sheenTint;
    float   subsurface;
    float   clearcoat;
    float   clearcoatGloss;
    float   eta;

    HD Principled(const Color3f& baseColor, float metallic, float roughness, const Material& m)
        : baseColor(baseColor), metallic(metallic), roughness(roughness), anisotropic(m.anisotropic),
          specTint(m.specTint), specTrans(m.specTrans), sheen(m.sheen), sheenTint(m.sheenTint),
          subsurface(m.flatness), clearcoat(m.clearcoat), clearcoatGloss(m.clearcoatGloss), eta(m.intIOR / m.extIOR) {}

    HD MicrofacetDistribution getMetalDistribution() const {
        float aspect = sqrt(1 - 0.9f * anisotropic);
        float alpha_x = fmaxf(0.0001f, roughness * roughness / aspect);
        float alpha_y = fmaxf(0.0001f, roughness * roughness * aspect);
        return MicrofacetDistribution(MICROFACET_GGX, alpha_x, alpha_y);
    }

    HD float pow5(float x) const {
        return x * x * x * x * x;
    }
    
    HD float schlickWeight(float cosTheta) const {
        return pow5(clamp(1.f - cosTheta, 0.f, 1.f));
    }

    HD float R_0(float eta) const {
        return ((eta - 1) * (eta - 1)) / ((eta + 1) * (eta + 1));
    }

    HD LobeProbs lobeProbs(const Vector3f& wo) const {
        if (CosTheta(wo) <= 0) return { 1.f, 0.f, 0.f, 0.f };   // inside: only glass

        float g = (1.f - metallic) * specTrans;
        float d = (1.f - metallic) * (1.f - specTrans);
        float c = 0.25f * clearcoat;
        float m = 1.f - specTrans * (1.f - metallic);
        float sum = g + d + c + m;
        return { g / sum, d / sum, c / sum, m / sum };
    }

    HD Color3f f_baseDiffuse(const Vector3f& wo, const Vector3f& wi) const {
        Vector3f h = normalize(wo + wi);
        float FD90 = 0.5f + 2.f * roughness * dot(wi, h) * dot(wi, h);
        float FD_i = (1 + (FD90 - 1) * schlickWeight(CosTheta(wi)));
        float FD_o = (1 + (FD90 - 1) * schlickWeight(CosTheta(wo)));
        Color3f val_baseDiffuse = baseColor * INV_PI * FD_i * FD_o;
        return val_baseDiffuse;
    }
    
    HD Color3f f_subsurface(const Vector3f& wo, const Vector3f& wi) const {
        Vector3f h = normalize(wo + wi);
        float FSS90 = roughness * dot(wi, h) * dot(wi, h);
        float FSS_i = (1 + (FSS90 - 1) * schlickWeight(CosTheta(wi)));
        float FSS_o = (1 + (FSS90 - 1) * schlickWeight(CosTheta(wo)));

        
        float volumerticAbsorption = 1.f / (CosTheta(wi) + CosTheta(wo));
        float mul = FSS_i * FSS_o * (volumerticAbsorption  - 0.5f) + 0.5f;

        Color3f val_subsurface = 1.25f * baseColor * INV_PI * mul;
        return val_subsurface;
    }

    HD Color3f f_diffuse(const Vector3f& wo, const Vector3f& wi) const {
        Color3f val_diffuse = (1 - subsurface) * f_baseDiffuse(wo, wi) + subsurface * f_subsurface(wo, wi);
        return val_diffuse;
    }

    HD Color3f f_metal(const Vector3f& wo, const Vector3f& wi) const {
        Vector3f h = normalize(wi + wo);

        Color3f C_tint = getLuminance(baseColor) > 0 ? baseColor / getLuminance(baseColor): Color3f(1.f);
        Color3f Ks = (1 - specTint) + specTint * C_tint;
        Color3f C0 = R_0(eta) * (1 - metallic) * Ks + metallic * baseColor;

        // Earlier version with missing dielectric specular reflection
        // Color3f Fm = baseColor + (Vector3f(1.f) - baseColor) * schlickWeight(dot(wi, h));
        Color3f Fm = C0 + (Color3f(1.f) - C0) * schlickWeight(dot(wi, h));


        float aspect = sqrt(1 - 0.9f * anisotropic);
        float alpha_x = fmaxf(0.0001f, roughness * roughness / aspect);
        float alpha_y = fmaxf(0.0001f, roughness * roughness * aspect);

        MicrofacetDistribution dist(MICROFACET_GGX, alpha_x, alpha_y);
        float Dm = dist.D(h);
        float Gm = dist.G(wi, wo, h);

        Color3f val_metal = Fm * Dm * Gm / (4.f * CosTheta(wo) * CosTheta(wi));
        return val_metal;
    }

    HD Color3f f_sheen(const Vector3f& wo, const Vector3f& wi) const {
        Vector3f h = normalize(wi + wo);
        Color3f C_tint = getLuminance(baseColor) > 0 ? baseColor / getLuminance(baseColor): Color3f(1.f);
        Color3f C_sheen = (1 - sheenTint) + sheenTint * C_tint;
        
        Color3f val_sheen = C_sheen * schlickWeight(dot(wi, h)) ;
        return val_sheen;
    }

    HD Color3f f_clearcoat(const Vector3f& wo, const Vector3f& wi) const {
        float aspect = sqrt(1 - 0.9f * anisotropic);

        MicrofacetDistribution distG(MICROFACET_GGX, 0.25f, 0.25f);
        Vector3f h = normalize(wi + wo);
        float Gc = distG.G(wi, wo, h);

        float alpha_g = (1 - clearcoatGloss) * 0.1f + clearcoatGloss * 0.001f;
        float alpha2 = alpha_g * alpha_g;
        float Dc = (alpha2 - 1.f) / (M_PI * logf(alpha2) * (1.f + (alpha2 - 1.f) * h.z * h.z));
        float R0 = R_0(1.5f);
        
        Color3f Fc = R0 + (1 - R0) * schlickWeight(abs(dot(wi, h)));

        Color3f val_clearcoat = Fc * Dc * Gc / (4.f * CosTheta(wo) * CosTheta(wi));
        return val_clearcoat;

    }
    HD RoughDielectric glass() const {
        float aspect = sqrt(1 - 0.9f * anisotropic);
        float alpha_x = fmaxf(0.0001f, roughness * roughness / aspect);
        float alpha_y = fmaxf(0.0001f, roughness * roughness * aspect);
        MicrofacetDistribution dist(MICROFACET_GGX, alpha_x, alpha_y);

        return RoughDielectric(Color3f(1.f), eta, 1.f, dist);
    }

    HD Color3f f_glass(const Vector3f& wo, const Vector3f& wi) const {
        bool reflected = CosTheta(wo) * CosTheta(wi) > 0;
        Color3f tint = reflected ? baseColor
                                : Color3f(sqrtf(baseColor.x), sqrtf(baseColor.y), sqrtf(baseColor.z));
        return tint * glass().eval(wo, wi);
    }


    // Evaluate the BRDF model
    HD Color3f eval(const Vector3f& wo, const Vector3f& wi) const {
        Color3f f = (1.f - metallic) * specTrans * f_glass(wo, wi);

        if (CosTheta(wo) > 0 && CosTheta(wi) > 0) {
            f +=  (1.f - metallic) * (1.f - specTrans) * f_diffuse(wo, wi)
                + (1.f - metallic) * sheen * f_sheen(wo, wi)
                + (1.f - specTrans * (1.f - metallic)) * f_metal(wo, wi)
                + Color3f(0.25f * clearcoat * f_clearcoat(wo, wi));
        }
        return f;
    }

    // Compute the density of sample() for a pair of directions
    HD float pdf(const Vector3f& wo, const Vector3f& wi) const {
        LobeProbs p = lobeProbs(wo);
        float result = p.glass * glass().pdf(wo, wi);

        if (CosTheta(wo) > 0 && CosTheta(wi) > 0) {
            Vector3f h = normalize(wo + wi);
            result += p.diffuse * Warp::squareToCosineHemispherePdf(wi);
            result += p.metal * getMetalDistribution().pdf(h) / (4.f * dot(wi, h));

            float alpha_g = (1 - clearcoatGloss) * 0.1f + clearcoatGloss * 0.001f;
            float alpha2 = alpha_g * alpha_g;
            float Dc = (alpha2 - 1.f) / (M_PI * logf(alpha2) * (1.f + (alpha2 - 1.f) * h.z * h.z));
            result += p.clearcoat * Dc * CosTheta(h) /(4.f * dot(wi, h));
        }
        return result;
    }
    

    // Draw a sample from the BRDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        LobeProbs p = lobeProbs(wo);
        Point2f s = s2;

        if (s.x < p.glass){
            s.x = s.x / p.glass;
            glass().sample(wo, bs, s);
            if (bs.pdf <= 0) return 0;
        }
        else if (s.x <  p.glass + p.diffuse){
            s.x = (s.x - p.glass) / (p.diffuse);
            
            bs.wi = Warp::squareToCosineHemisphere(s);
            bs.flags = BXDF_DIFFUSE_REFLECTION;

        }
        else if (s.x < p.glass + p.diffuse + p.clearcoat){
            s.x = (s.x - p.glass - p.diffuse) / p.clearcoat;

            float alpha_g = (1 - clearcoatGloss) * 0.1f + clearcoatGloss * 0.001f;
            float alpha2 = alpha_g * alpha_g;
            float cosH = sqrtf((1.f - powf(alpha2, 1.f - s.x)) / (1.f - alpha2));
            float sinH = sqrtf(fmaxf(0.f, 1.f - cosH * cosH));
            float phi = 2.f * M_PI * s.y;
            Vector3f h(sinH * cosf(phi), sinH * sinf(phi), cosH);

            bs.wi = h * (2.f * dot(wo, h)) - wo;
            bs.flags = BXDF_GLOSSY_REFLECTION;

            if (CosTheta(bs.wi) <= 0) return 0;
        }
        else{
            // metal 
            s.x = (s.x - p.glass - p.diffuse - p.clearcoat) / p.metal;
            Vector3f h = getMetalDistribution().sampleNormal(s);

            bs.wi = h * (2.f * dot(wo, h)) - wo;
            bs.flags = BXDF_GLOSSY_REFLECTION;
            if (CosTheta(bs.wi) <= 0) return 0;
        }

        bs.pdf = pdf(wo, bs.wi);

        return bs.pdf > 0.f ? eval(wo, bs.wi) * AbsCosTheta(bs.wi) / bs.pdf : Color3f(0.f);
    }
};

} // namespace futaba
