#pragma once

#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#include "proplist.h"
#include "scene.cuh"

namespace futaba {

// Rotation part of a to_world matrix as a frame (columns x, y, z)
inline Frame frameFromMatrix(const Matrix4f& M) {
    Frame f;
    f.s = normalize(Vector3f(M.m[0][0], M.m[1][0], M.m[2][0]));
    f.t = normalize(Vector3f(M.m[0][1], M.m[1][1], M.m[2][1]));
    f.n = normalize(Vector3f(M.m[0][2], M.m[1][2], M.m[2][2]));
    return f;
}

/// instanceId is filled in by the scene loader when the shape is placed.
inline Emitter make_area_emitter(const PropertyList& props, const Matrix4f&) {
    Emitter e;
    e.type = EmitterType::Area;
    e.area.radiance   = props.getColor("radiance", Color3f(0.f));
    e.area.twoSided   = props.getBoolean("two_sided", false);
    e.area.instanceId = 0;
    e.area.textureId  = -1;
    return e;
}

/// The image is loaded by the scene loader into textureId.
inline Emitter make_envmap_emitter(const PropertyList& props, const Matrix4f& toWorld) {
    Emitter e;
    e.type = EmitterType::Envmap;
    e.envmap = EnvmapEmitter{ Color3f(props.getFloat("scale", 1.f)), frameFromMatrix(toWorld), -1 };
    return e;
}

// An envmap over one white texel; the radiance is its scale
inline Emitter make_constant_emitter(const PropertyList& props, const Matrix4f& toWorld) {
    Emitter e;
    e.type = EmitterType::Envmap;
    const Color3f radiance = props.isFloat("radiance") ? Color3f(props.getFloat("radiance"))
                                                       : props.getColor("radiance", Color3f(1.f));
    e.envmap = EnvmapEmitter{ radiance, frameFromMatrix(toWorld), -1 };
    return e;
}

// Mitsuba: intensity in W/sr; the position is `position`, or else the origin moved by to_world.
inline Emitter make_point_emitter(const PropertyList& props, const Matrix4f& toWorld) {
    Emitter e;
    e.type = EmitterType::Point;
    e.point.intensity = props.getColor("intensity", Color3f(1.f));
    e.point.position  = props.getPoint("position", toWorld * Point3f(0.f));
    return e;
}

// Mitsuba: intensity in W/sr along the axis; cutoff_angle and beam_width are half-angles in
// degrees (defaults 20 and 3/4 of the cutoff). It shines along to_world's +z.
inline Emitter make_spot_emitter(const PropertyList& props, const Matrix4f& toWorld) {
    const float cutoffDeg = props.getFloat("cutoff_angle", 20.f);
    const float cutoff    = degToRad(cutoffDeg);
    const float beam      = std::min(degToRad(props.getFloat("beam_width", 0.75f * cutoffDeg)), cutoff);

    Emitter e;
    e.type = EmitterType::Spot;
    e.spot.intensity     = props.getColor("intensity", Color3f(1.f));
    e.spot.position      = toWorld * Point3f(0.f);
    e.spot.axis          = normalize(toWorld * Vector3f(0.f, 0.f, 1.f));
    e.spot.cosBeam       = cosf(beam);
    e.spot.cosCutoff     = cosf(cutoff);
    e.spot.cutoff        = cutoff;
    e.spot.invTransition = cutoff > beam ? 1.f / (cutoff - beam) : 0.f;
    return e;
}

// To add an emitter: write a builder above and register its XML type name here.
using EmitterBuilderFn = Emitter (*)(const PropertyList&, const Matrix4f& toWorld);

inline const std::unordered_map<std::string, EmitterBuilderFn>& emitterBuilders() {
    static const std::unordered_map<std::string, EmitterBuilderFn> builders = {
        { "area",     make_area_emitter     },
        { "envmap",   make_envmap_emitter   },
        { "constant", make_constant_emitter },
        { "point",    make_point_emitter    },
        { "spot",     make_spot_emitter     },
    };
    return builders;
}

// Returns false and adds a warning for unknown types.
inline bool makeEmitter(const std::string&        type,
                        const PropertyList&       props,
                        const Matrix4f&           toWorld,
                        Emitter&                  out,
                        std::vector<std::string>& warnings)
{
    const auto it = emitterBuilders().find(type);
    if (it != emitterBuilders().end()) {
        out = it->second(props, toWorld);
        return true;
    }

    warnings.push_back("Emitter type '" + type + "' is not supported yet, ignored. "
                       "Add it to emitter.cuh and a builder to emitter_builders.h.");
    return false;
}

} // namespace futaba
