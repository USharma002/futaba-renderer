#pragma once

#include "types.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"
#include "diffuse.cuh"
#include "dielectric.cuh"
#include "microfacet.cuh"
#include "mirror.cuh"
#include "rough_dielectric.cuh"
#include "thin_dielectric.cuh"
#include "plastic.cuh"
#include "rough_conductor.cuh"
#include "rough_plastic.cuh"
#include "conductor.cuh"
#include "null_bsdf.cuh"
#include "diffuse_transmission.cuh"
#include "principled.cuh"

namespace futaba {

// The BSDF at one surface point, built by Scene::bsdf() from the hit's Material
// with its textures already looked up. The model of `type` is created where it is used.
struct BSDF {
    BSDFType        type     = BSDF_ID_DIFFUSE;
    Frame           frame;           // shading frame
    
    bool            twoSided = false;
    const Material* material = nullptr;

    Color3f         albedo;
    Color3f         specularReflectance;
    Color3f         specularTransmittance = Color3f(1.f);
    float           alphaU = 0.1f;
    float           alphaV = 0.1f;
    PrincipledParams principledParams;

    // Samples wi for the given wo. Returns f * |cos theta_i| / pdf; bs.wi is in world space.
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& u) const {
        Vector3f woLocal = frame.to_local(wo);
        
        const bool flip = twoSided && woLocal.z < 0;
        if (flip) woLocal.z = -woLocal.z;
        Color3f weight;
        const Material& m = *material;

        switch (type) {
            case BSDF_ID_DIELECTRIC: {
                Dielectric dielectric(albedo, m.intIOR, m.extIOR);
                weight = dielectric.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_MIRROR: {
                Mirror mirror(albedo);
                weight = mirror.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_MICROFACET: {
                Microfacet microfacet(albedo, m.intIOR, m.extIOR,
                                      MicrofacetDistribution(m.distribution, alphaU, alphaV));
                weight = microfacet.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_ROUGH_DIELECTRIC: {
                RoughDielectric roughDielectric(albedo, m.intIOR, m.extIOR,
                                                MicrofacetDistribution(m.distribution, alphaU, alphaV));
                weight = roughDielectric.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_THIN_DIELECTRIC: {
                ThinDielectric thinDielectric(albedo, m.intIOR, m.extIOR);
                weight = thinDielectric.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_PLASTIC: {
                Plastic plastic(albedo, specularReflectance, m.intIOR, m.extIOR, m.nonlinear);
                weight = plastic.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_ROUGH_CONDUCTOR: {
                RoughConductor roughConductor(m.eta / m.extIOR, m.k / m.extIOR, specularReflectance,
                                              MicrofacetDistribution(m.distribution, alphaU, alphaV));
                weight = roughConductor.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_ROUGH_PLASTIC: {
                RoughPlastic roughPlastic(albedo, specularReflectance, m.intIOR, m.extIOR, m.nonlinear,
                                          MicrofacetDistribution(m.distribution, alphaU, alphaU),
                                          m.roughTransmittance, m.roughInternalReflectance);
                weight = roughPlastic.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_CONDUCTOR: {
                Conductor conductor(m.eta / m.extIOR, m.k / m.extIOR, specularReflectance);
                weight = conductor.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_NULL: {
                NullBSDF nullBsdf;
                weight = nullBsdf.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_DIFFUSE_TRANSMISSION: {
                DiffuseTransmission diffuseTransmission(albedo, specularTransmittance);
                weight = diffuseTransmission.sample(woLocal, bs, u);
                break;
            }
            case BSDF_ID_PRINCIPLED: {
                Principled principled(albedo, principledParams, m.intIOR / m.extIOR);
                weight = principled.sample(woLocal, bs, u);
                break;
            }
            default: {
                Diffuse diffuse(albedo);
                weight = diffuse.sample(woLocal, bs, u);
                break;
            }
        }

        if (type == BSDF_ID_DIELECTRIC || type == BSDF_ID_THIN_DIELECTRIC || type == BSDF_ID_ROUGH_DIELECTRIC) {
            const Color3f tint = bs.isTransmission() ? specularTransmittance : specularReflectance;
            weight = weight * tint;
        }
        if (flip) bs.wi.z = -bs.wi.z;
        bs.wi = frame.to_world(bs.wi);
        
        return weight;
    }

    // f(wo, wi) * |cos theta_i|
    HD Color3f eval(const Vector3f& wo, const Vector3f& wi) const {
        Vector3f woLocal = frame.to_local(wo);
        Vector3f wiLocal = frame.to_local(wi);

        if (twoSided && woLocal.z < 0) {
            woLocal.z = -woLocal.z;
            wiLocal.z = -wiLocal.z;
        }

        Color3f f = Color3f(0.f);
        const Material& m = *material;

        switch (type) {
            case BSDF_ID_DIELECTRIC: {
                Dielectric dielectric(albedo, m.intIOR, m.extIOR);
                f = dielectric.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_MIRROR: {
                Mirror mirror(albedo);
                f = mirror.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_MICROFACET: {
                Microfacet microfacet(albedo, m.intIOR, m.extIOR,
                                      MicrofacetDistribution(m.distribution, alphaU, alphaV));
                f = microfacet.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_ROUGH_DIELECTRIC: {
                RoughDielectric roughDielectric(albedo, m.intIOR, m.extIOR,
                                                MicrofacetDistribution(m.distribution, alphaU, alphaV));
                f = roughDielectric.eval(woLocal, wiLocal);
                f = f * (woLocal.z * wiLocal.z < 0.f ? specularTransmittance : specularReflectance);
                break;
            }
            case BSDF_ID_THIN_DIELECTRIC: {
                ThinDielectric thinDielectric(albedo, m.intIOR, m.extIOR);
                f = thinDielectric.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_PLASTIC: {
                Plastic plastic(albedo, specularReflectance, m.intIOR, m.extIOR, m.nonlinear);
                f = plastic.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_ROUGH_CONDUCTOR: {
                RoughConductor roughConductor(m.eta / m.extIOR, m.k / m.extIOR, specularReflectance,
                                              MicrofacetDistribution(m.distribution, alphaU, alphaV));
                f = roughConductor.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_ROUGH_PLASTIC: {
                RoughPlastic roughPlastic(albedo, specularReflectance, m.intIOR, m.extIOR, m.nonlinear,
                                          MicrofacetDistribution(m.distribution, alphaU, alphaU),
                                          m.roughTransmittance, m.roughInternalReflectance);
                f = roughPlastic.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_CONDUCTOR: {
                Conductor conductor(m.eta / m.extIOR, m.k / m.extIOR, specularReflectance);
                f = conductor.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_NULL: {
                NullBSDF nullBsdf;
                f = nullBsdf.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_DIFFUSE_TRANSMISSION: {
                DiffuseTransmission diffuseTransmission(albedo, specularTransmittance);
                f = diffuseTransmission.eval(woLocal, wiLocal);
                break;
            }
            case BSDF_ID_PRINCIPLED: {
                Principled principled(albedo, principledParams, m.intIOR / m.extIOR);
                f = principled.eval(woLocal, wiLocal);
                break;
            }
            default: {
                Diffuse diffuse(albedo);
                f = diffuse.eval(woLocal, wiLocal);
                break;
            }
        }

        return f * AbsCosTheta(wiLocal);
    }

    // Solid-angle density of sample() choosing wi
    HD float pdf(const Vector3f& wo, const Vector3f& wi) const {
        Vector3f woLocal = frame.to_local(wo);
        Vector3f wiLocal = frame.to_local(wi);

        if (twoSided && woLocal.z < 0) {
            woLocal.z = -woLocal.z;
            wiLocal.z = -wiLocal.z;
        }

        const Material& m = *material;

        switch (type) {
            case BSDF_ID_DIELECTRIC: {
                Dielectric dielectric(albedo, m.intIOR, m.extIOR);
                return dielectric.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_MIRROR: {
                Mirror mirror(albedo);
                return mirror.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_MICROFACET: {
                Microfacet microfacet(albedo, m.intIOR, m.extIOR,
                                      MicrofacetDistribution(m.distribution, alphaU, alphaV));
                return microfacet.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_ROUGH_DIELECTRIC: {
                RoughDielectric roughDielectric(albedo, m.intIOR, m.extIOR,
                                                MicrofacetDistribution(m.distribution, alphaU, alphaV));
                return roughDielectric.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_THIN_DIELECTRIC: {
                ThinDielectric thinDielectric(albedo, m.intIOR, m.extIOR);
                return thinDielectric.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_PLASTIC: {
                Plastic plastic(albedo, specularReflectance, m.intIOR, m.extIOR, m.nonlinear);
                return plastic.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_ROUGH_CONDUCTOR: {
                RoughConductor roughConductor(m.eta / m.extIOR, m.k / m.extIOR, specularReflectance,
                                              MicrofacetDistribution(m.distribution, alphaU, alphaV));
                return roughConductor.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_ROUGH_PLASTIC: {
                RoughPlastic roughPlastic(albedo, specularReflectance, m.intIOR, m.extIOR, m.nonlinear,
                                          MicrofacetDistribution(m.distribution, alphaU, alphaU),
                                          m.roughTransmittance, m.roughInternalReflectance);
                return roughPlastic.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_CONDUCTOR: {
                Conductor conductor(m.eta / m.extIOR, m.k / m.extIOR, specularReflectance);
                return conductor.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_NULL: {
                NullBSDF nullBsdf;
                return nullBsdf.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_DIFFUSE_TRANSMISSION: {
                DiffuseTransmission diffuseTransmission(albedo, specularTransmittance);
                return diffuseTransmission.pdf(woLocal, wiLocal);
            }
            case BSDF_ID_PRINCIPLED: {
                Principled principled(albedo, principledParams, m.intIOR / m.extIOR);
                return principled.pdf(woLocal, wiLocal);
            }
            default: {
                Diffuse diffuse(albedo);
                return diffuse.pdf(woLocal, wiLocal);
            }
        }
    }

    // BxDFFlags of every lobe this BSDF has
    HD BxDFFlags flags() const {
        switch (type) {
            case BSDF_ID_DIELECTRIC:
            case BSDF_ID_THIN_DIELECTRIC:  return BXDF_SPECULAR_REFLECTION | BXDF_SPECULAR_TRANSMISSION;
            case BSDF_ID_MIRROR:
            case BSDF_ID_CONDUCTOR:        return BXDF_SPECULAR_REFLECTION;
            case BSDF_ID_MICROFACET:       return BXDF_GLOSSY_REFLECTION | BXDF_DIFFUSE_REFLECTION;
            case BSDF_ID_ROUGH_DIELECTRIC: return BXDF_GLOSSY_REFLECTION | BXDF_GLOSSY_TRANSMISSION;
            case BSDF_ID_PLASTIC:          return BXDF_SPECULAR_REFLECTION | BXDF_DIFFUSE_REFLECTION;
            case BSDF_ID_ROUGH_CONDUCTOR:  return BXDF_GLOSSY_REFLECTION;
            case BSDF_ID_ROUGH_PLASTIC:    return BXDF_GLOSSY_REFLECTION | BXDF_DIFFUSE_REFLECTION;
            case BSDF_ID_NULL:             return BXDF_SPECULAR_TRANSMISSION;
            case BSDF_ID_DIFFUSE_TRANSMISSION:
                                           return BXDF_DIFFUSE_REFLECTION | BXDF_DIFFUSE_TRANSMISSION;
            case BSDF_ID_PRINCIPLED:       return BXDF_DIFFUSE_REFLECTION | BXDF_GLOSSY_REFLECTION | BXDF_GLOSSY_TRANSMISSION;
            default:                      return BXDF_DIFFUSE_REFLECTION;
        }
    }
};

} // namespace futaba
