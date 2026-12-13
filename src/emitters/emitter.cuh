#pragma once

#include <cstdint>
#include "area.cuh"
#include "envmap.cuh"
#include "point.cuh"
#include "spotlight.cuh"

namespace futaba {

enum class EmitterType : uint32_t {
    None   = 0,
    Area   = 1,
    Envmap = 2,
    Point  = 3,
    Spot   = 4,
};

// One light in Scene::emitters. Only the member of `type` is valid.
struct Emitter {
    EmitterType type = EmitterType::None;

    union {
        AreaEmitter   area;
        EnvmapEmitter envmap;
        PointLightEmitter point;
        SpotLightEmitter  spot;
    };

    HD Emitter() : area() {}

    // Radiance arriving from the light at si (si.wo points away from the light)
    HD Color3f eval(const SurfaceInteraction& si, const EmitterContext& ctx) const {
        switch (type) {
            case EmitterType::Area:   return area.eval(si, ctx);
            case EmitterType::Envmap: return envmap.eval(si, ctx);
            case EmitterType::Point:  return point.eval(si, ctx);
            case EmitterType::Spot:   return spot.eval(si, ctx);
            default:                  return Color3f(0.f);
        }
    }

    // Solid-angle density of sample() from ref choosing the point lightHit
    HD float pdf(const Point3f& ref, const SurfaceInteraction& lightHit, const EmitterContext& ctx) const {
        switch (type) {
            case EmitterType::Area:   return area.pdf(ref, lightHit, ctx);
            case EmitterType::Envmap: return envmap.pdf(ref, lightHit, ctx);
            case EmitterType::Point:  return point.pdf(ref, lightHit, ctx);
            case EmitterType::Spot:   return spot.pdf(ref, lightHit, ctx);
            default:                  return 0.f;
        }
    }

    HD EmitterSample sample(const Point3f& ref, const Point2f& u, const EmitterContext& ctx) const {
        switch (type) {
            case EmitterType::Area:   return area.sample(ref, u, ctx);
            case EmitterType::Envmap: return envmap.sample(ref, u, ctx);
            case EmitterType::Point:  return point.sample(ref, u, ctx);
            case EmitterType::Spot:   return spot.sample(ref, u, ctx);
            default:                  return EmitterSample{};
        }
    }
};

} // namespace futaba
