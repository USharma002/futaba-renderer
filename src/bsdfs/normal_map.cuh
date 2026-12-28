#pragma once

#include "surface_interaction.cuh"

namespace futaba {

// The shading frame with the normal map's normal; c is the map's colour at si.uv
HD Frame normalMapFrame(const SurfaceInteraction& si, const Color3f& c) {
    const Vector3f d = 2.f * c - 1.f;   // [0, 1] to [-1, 1]
    const Vector3f n = normalize(si.frame.to_world(d));
    return Frame(n, si.dpdu);
}

} // namespace futaba
