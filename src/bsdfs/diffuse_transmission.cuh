#pragma once

#include "types.cuh"
#include "common.cuh"
#include "warp.cuh"
#include "frame.cuh"
#include "bsdf_sample.cuh"

namespace futaba {

/// Diffuse reflection R / pi on the side of wo and diffuse transmission T / pi through it (pbrt-v4)
struct DiffuseTransmission {
    Color3f reflectance;
    Color3f transmittance;

    HD DiffuseTransmission(const Color3f& r, const Color3f& t) : reflectance(r), transmittance(t) {}

    // Probability of sampling reflection
    HD float probReflection() const {
        const float r = getLuminance(reflectance);
        const float t = getLuminance(transmittance);
        return r / (r + t);
    }

    HD static bool sameSide(const Vector3f& a, const Vector3f& b) {
        return Frame::cos_theta(a) * Frame::cos_theta(b) > 0.f;
    }

    HD Color3f eval(const Vector3f& wo, const BSDFSample& bs) const {
        return (sameSide(wo, bs.wi) ? reflectance : transmittance) * INV_PI;
    }

    HD float pdf(const Vector3f& wo, const BSDFSample& bs) const {
        const float pR = probReflection();
        return (sameSide(wo, bs.wi) ? pR : 1.f - pR) * fabsf(Frame::cos_theta(bs.wi)) * INV_PI;
    }

    HD Color3f sample(const Vector3f& wo, BSDFSample& bs, const Point2f& s2) const {
        const float pR = probReflection();
        const bool reflect = s2.x < pR;
        const Point2f u(reflect ? s2.x / pR : (s2.x - pR) / (1.f - pR), s2.y);

        bs.wi = Warp::squareToCosineHemisphere(u);
        if (sameSide(wo, bs.wi) != reflect) bs.wi.z = -bs.wi.z;
        bs.flags = reflect ? BXDF_DIFFUSE_REFLECTION : BXDF_DIFFUSE_TRANSMISSION;
        bs.pdf = pdf(wo, bs);
        bs.value = eval(wo, bs);
        return reflect ? reflectance / pR : transmittance / (1.f - pR);
    }
};

} // namespace futaba
