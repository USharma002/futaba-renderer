#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "frame.cuh"
#include "material.cuh"
#include "bsdf_sample.cuh"
#include "microfacet_distribution.cuh"

namespace futaba {

/// Rough dielectric BSDF (Walter et al. 2007)
struct RoughDielectric {
    Color3f albedo;
    float intIOR;
    float extIOR;
    MicrofacetDistribution distrib;

    HD RoughDielectric() : albedo(1.f), intIOR(1.5046f), extIOR(1.000277f) {}
    HD RoughDielectric(const Color3f& a, float intIOR, float extIOR, const MicrofacetDistribution& distrib)
        : albedo(a), intIOR(intIOR), extIOR(extIOR), distrib(distrib) {}

    /// Evaluate the BSDF model
    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        Vector3f wm;
        float eta;
        if (!halfVector(wo, bs.wi, wm, eta)) return 0;

        float cosO = Frame::cos_theta(wo), cosI = Frame::cos_theta(bs.wi);
        float dO = dot(wo, wm), dI = dot(bs.wi, wm);
        float F = fresnel(dO, extIOR, intIOR);
        float DG = distrib.D(wm) * distrib.G(bs.wi, wo, wm);

        if (cosO * cosI > 0) return albedo * fabsf(F * DG / (4.f * cosI * cosO));
        return albedo * fabsf((1.f - F) * DG * dI * dO / (cosI * cosO * Sqr(dO + eta * dI)));
    }

    /// Compute the density of sample() for a pair of directions
    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        Vector3f wm;
        float eta;
        if (!halfVector(wo, bs.wi, wm, eta)) return 0;

        float dO = dot(wo, wm), dI = dot(bs.wi, wm);
        float pm = sampleDistrib(wo).pdf(wm);
        float pR = probR(wo);

        if (Frame::cos_theta(wo) * Frame::cos_theta(bs.wi) > 0) return pR * pm / (4.f * fabsf(dI));
        return (1.f - pR) * pm * fabsf(eta * eta * dI / Sqr(dO + eta * dI));
    }

    /// Draw a sample from the BSDF model
    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        float cosO = Frame::cos_theta(wo);
        if (cosO == 0) return 0;

        Point2f s = s2;
        float pR = probR(wo);
        bool reflect = s.x < pR;
        s.x = reflect ? s.x / pR : (s.x - pR) / (1.f - pR);
        Vector3f wm = sampleDistrib(wo).sampleNormal(s);
        if (dot(wo, wm) * cosO <= 0.f) return 0;

        if (reflect) {
            bs.wi = wm * (2.f * dot(wo, wm)) - wo;
            bs.eta = 1;
            bs.flags = BXDF_GLOSSY_REFLECTION;
            if (Frame::cos_theta(bs.wi) * cosO <= 0) return 0;
        } else {
            if (!refract(wo, wm, intIOR / extIOR, bs.wi)) return 0;
            bs.eta = cosO > 0 ? extIOR / intIOR : intIOR / extIOR;
            bs.flags = BXDF_GLOSSY_TRANSMISSION;
            if (Frame::cos_theta(bs.wi) * cosO >= 0) return 0;
        }

        bs.pdf = pdf(wo, bs);
        bs.value = eval(wo, bs);
        if (bs.pdf <= 0) return 0;

        return bs.value * Frame::abs_cos_theta(bs.wi) / bs.pdf;
    }

    HD float probR(const Vector3f& wo) const {
        return clamp(fresnel(Frame::cos_theta(wo), extIOR, intIOR), 0.05f, 0.95f);
    }

    /// Walter's trick: a slightly wider lobe for sampling lowers the weights
    HD MicrofacetDistribution sampleDistrib(const Vector3f& wo) const {
        float k = 1.2f - 0.2f * sqrtf(Frame::abs_cos_theta(wo));
        return MicrofacetDistribution(distrib.type, distrib.alphaU * k, distrib.alphaV * k);
    }

    HD bool halfVector(const Vector3f& wo, const Vector3f& wi, Vector3f& wm, float& eta) const {
        float cosO = Frame::cos_theta(wo), cosI = Frame::cos_theta(wi);
        if (cosO == 0 || cosI == 0) return false;

        eta = cosO * cosI > 0 ? 1.f : (cosO > 0 ? intIOR / extIOR : extIOR / intIOR);
        wm = wo + wi * eta;
        float len = wm.length();
        if (len == 0) return false;
        wm = wm / len;
        if (wm.z < 0) wm = -wm;

        return dot(wo, wm) * cosO > 0 && dot(wi, wm) * cosI > 0;
    }

    HD static bool refract(const Vector3f& wo, Vector3f n, float eta, Vector3f& wt) {
        float cosO = dot(wo, n);
        if (cosO < 0) {
            eta = 1.f / eta;
            cosO = -cosO;
            n = -n;
        }
        float sin2T = (1.f - cosO * cosO) / (eta * eta);
        if (sin2T >= 1.f) return false;
        float cosT = sqrtf(1.f - sin2T);
        wt = -wo / eta + n * (cosO / eta - cosT);
        return true;
    }
};

} // namespace futaba
