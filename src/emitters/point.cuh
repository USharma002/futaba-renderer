#pragma once

#include <cstdint>
#include "types.cuh"
#include "surface_interaction.cuh"
#include "emitter_sample.cuh"


namespace futaba{

// Point light at position with intensity (W/sr); delta in position, so only NEE reaches it.
struct PointLightEmitter{
    Color3f         intensity;
    Point3f         position;

    HD Color3f eval(const SurfaceInteraction& /*si*/, const EmitterContext& /*ctx*/) const {
        return Color3f(0.f);
    }

    HD float luminance(const EmitterContext& /*ctx*/) const {
        return getLuminance(intensity);
    }

    HD float power(const EmitterContext& ctx) const {
        return 4.f * (float)M_PI * luminance(ctx);
    }

    HD float pdf(const Point3f& /*ref*/, const SurfaceInteraction& /*lightHit*/, const EmitterContext& /*ctx*/) const {
        return 0.f;
    }

    HD EmitterSample sample(const Point3f& ref, const Point2f& /*u*/, const EmitterContext& /*ctx*/) const {

        Vector3f d = position - ref;
        float dist = length(d);
        if (dist <= 0.f)
            return EmitterSample{};

        Vector3f wi = d / dist;
        Vector3f n  = -wi;

        float pdf = 1.f;
        EmitterSample es{position, n, wi, dist, pdf, intensity / (dist*dist)};
        es.isDelta = true;

        return es;
    }
};

}
