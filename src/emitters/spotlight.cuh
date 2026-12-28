#pragma once

#include <cstdint>
#include "types.cuh"
#include "surface_interaction.cuh"
#include "emitter_sample.cuh"
#include "light_bvh.cuh"


namespace futaba{

// Spot light at position shining along axis; full intensity inside θb, falling linearly to 0 at θc
struct SpotLightEmitter{
    Color3f  intensity;      // I0, W/sr along the axis
    Point3f  position;
    Vector3f axis;           // unit length

    float    cosBeam;        // cos(θb)
    float    cosCutoff;      // cos(θc)
    float    cutoff;         // θc, radians
    float    invTransition;  // 1 / (θc - θb), radians⁻¹

    HD Color3f eval(const SurfaceInteraction& /*si*/, const EmitterContext& /*ctx*/) const {
        return Color3f(0.f);
    }

    HD float luminance(const EmitterContext& /*ctx*/) const {
        return getLuminance(intensity);
    }

    HD float power(const EmitterContext& ctx) const {
        return 2.f * (float)M_PI * (1.f - 0.5f * (cosBeam + cosCutoff)) * luminance(ctx);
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
        
        float cosTheta = clamp(dot(axis, -wi), -1.f, 1.f);
        float pdf = 1.f;

        const float f = falloff(cosTheta);
        if (f <= 0.f)
            return EmitterSample{};
        Color3f value = intensity * f / (dist * dist);

        EmitterSample es{position, wi, dist, pdf, value };
        es.isDelta = true;

        return es;
    }

    HD float falloff(float cosTheta) const {
        if(cosTheta >= cosBeam) return 1.f;

        if(cosCutoff < cosTheta && cosTheta < cosBeam){
            return (cutoff - acosf(cosTheta)) * invTransition;
        }
        
        return 0.f;
    }

    LightBounds bounds(const EmitterContext& ctx) const {
        LightBounds lb;
        lb.box.expand(position);
        lb.power      = luminance(ctx);
        lb.normalCone = DirectionCone(axis, cosBeam);
        lb.cosTheta_e = cosf(cutoff - acosf(cosBeam));
        return lb;
    }

};

}
