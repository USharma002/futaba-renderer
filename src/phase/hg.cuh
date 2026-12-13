#pragma once

#include "types.cuh"
#include "common.cuh"
#include "frame.cuh"
#include "phase_sample.cuh"

namespace futaba {

HD float HenyeyGreenstein(float cosTheta, float g) {
    const float denom = 1.f + Sqr(g) + 2.f * g * cosTheta;
    return INV_FOURPI * (1.f - Sqr(g)) / (denom * sqrtf(denom));
}

HD Vector3f SampleHenyeyGreenstein(const Vector3f& wo, float g, const Point2f& u, float& pdf) {
    float cosTheta;
    if (fabsf(g) < 1e-3f)
        cosTheta = 1.f - 2.f * u.x;
    else
        cosTheta = -1.f / (2.f * g) * (1.f + Sqr(g) - Sqr((1.f - Sqr(g)) / (1.f + g - 2.f * g * u.x)));

    const float sinTheta = sqrtf(fmaxf(0.f, 1.f - Sqr(cosTheta)));
    const float phi      = 2.f * (float)M_PI * u.y;
    const Vector3f wi    = Frame(wo).to_world(Vector3f(sinTheta * cosf(phi), sinTheta * sinf(phi), cosTheta));

    pdf = HenyeyGreenstein(cosTheta, g);
    return wi;
}

struct HGPhaseFunction {
    Color3f g = Color3f(0.f);

    HD HGPhaseFunction(const Color3f& g = Color3f(0.f)) : g(g) {}

    HD Color3f p(const Vector3f& wo, const Vector3f& wi) const {
        const float cosTheta = dot(wo, wi);
        return Color3f(HenyeyGreenstein(cosTheta, g.x),
                       HenyeyGreenstein(cosTheta, g.y),
                       HenyeyGreenstein(cosTheta, g.z));
    }

    HD PhaseFunctionSample sample(const Vector3f& wo, const Point2f& u) const {
        const int channel = u.x < 1.f / 3.f ? 0 : (u.x < 2.f / 3.f ? 1 : 2);
        const Point2f reused(u.x * 3.f - (float)channel, u.y);

        float channelPdf;
        const Vector3f wi = SampleHenyeyGreenstein(wo, g[channel], reused, channelPdf);
        return PhaseFunctionSample{ p(wo, wi), wi, pdf(wo, wi) };
    }

    HD float pdf(const Vector3f& wo, const Vector3f& wi) const {
        const Color3f lobes = p(wo, wi);
        return (lobes.x + lobes.y + lobes.z) / 3.f;
    }
};

} // namespace futaba
