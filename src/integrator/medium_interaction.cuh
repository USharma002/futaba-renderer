#pragma once

#include "types.cuh"
#include "phase.cuh"

namespace futaba {

// Scattering event inside a medium
struct MediumInteraction {
    float         t;
    Point3f       p;
    Vector3f      wo;
    PhaseFunction phase;

    HD MediumInteraction() : t(infinity()), p(0.f), wo(0.f), phase() {}
};

} // namespace futaba
