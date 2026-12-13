#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "frame.cuh"
#include "bsdf_sample.cuh"
#include "material.cuh"

namespace futaba {

/// Smooth plastic: delta specular coat over a diffuse base with internal scattering
struct Plastic {
    Color3f diffuse;
    Color3f specular;
    float intIOR;
    float extIOR;
    bool nonlinear;
    float fdrInt;

    HD Plastic() : diffuse(0.5f), specular(1.f), intIOR(1.49f), extIOR(1.000277f), nonlinear(false) {
        fdrInt = fresnelDiffuseReflectance(extIOR / intIOR);
    }
    HD Plastic(const Color3f& kd, const Color3f& ks, float intIOR, float extIOR, bool nonlinear)
        : diffuse(kd), specular(ks), intIOR(intIOR), extIOR(extIOR), nonlinear(nonlinear) {
        fdrInt = fresnelDiffuseReflectance(extIOR / intIOR);
    }

    /// Evaluate the diffuse part (the specular part is a delta)
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        float cosO = Frame::cos_theta(wo), cosI = Frame::cos_theta(bs.wi);
        if (cosO <= 0 || cosI <= 0) return 0;

        float Fo = fresnel(cosO, extIOR, intIOR), Fi = fresnel(cosI, extIOR, intIOR);
        return base() * (INV_PI * Sqr(extIOR / intIOR) * (1.f - Fo) * (1.f - Fi));
    }

    /// Density of sample() choosing the diffuse part
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        if (Frame::cos_theta(wo) <= 0 || Frame::cos_theta(bs.wi) <= 0) return 0;
        return (1.f - probSpecular(wo)) * Warp::squareToCosineHemispherePdf(bs.wi);
    }

    /// Draw a sample from the BSDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        float cosO = Frame::cos_theta(wo);
        if (cosO <= 0) return 0;

        float Fo = fresnel(cosO, extIOR, intIOR);
        float pS = probSpecular(wo);
        bs.eta = 1;

        if (s2.x < pS) {
            bs.wi = Frame::reflect(wo);
            bs.pdf = pS;
            bs.flags = BXDF_SPECULAR_REFLECTION;
            bs.value = 0;
            return specular * (Fo / pS);
        }

        bs.wi = Warp::squareToCosineHemisphere(Point2f((s2.x - pS) / (1.f - pS), s2.y));
        bs.flags = BXDF_DIFFUSE_REFLECTION;
        bs.pdf = pdf(wo, bs);
        bs.value = eval(wo, bs);
        if (bs.pdf <= 0) return 0;

        return bs.value * Frame::cos_theta(bs.wi) / bs.pdf;
    }

    HD Color3f base() const {
        if (nonlinear) return diffuse / (Color3f(1.f) - diffuse * fdrInt);
        return diffuse / (1.f - fdrInt);
    }

    HD float probSpecular(const Vector3f& wo) const {
        float Fo = fresnel(Frame::cos_theta(wo), extIOR, intIOR);
        float d = (diffuse.x + diffuse.y + diffuse.z) / 3.f, s = (specular.x + specular.y + specular.z) / 3.f;
        float w = s / fmaxf(d + s, 1e-6f);
        float pS = Fo * w, pD = (1.f - Fo) * (1.f - w);
        return pS / (pS + pD);
    }
};

} // namespace futaba
