#pragma once

#include "types.cuh"
#include "phase.cuh"

namespace futaba {

enum MediumType {
    MEDIUM_ID_HOMOGENEOUS = 0,
};

struct Medium {
    MediumType    type    = MEDIUM_ID_HOMOGENEOUS;
    Color3f       sigma_a = Color3f(0.f);
    Color3f       sigma_s = Color3f(0.f);
    PhaseFunction phase;
};

// Indices into Scene::media; -1 is vacuum
struct MediumInterface {
    int inside  = -1;
    int outside = -1;

    HD bool isMediumTransition() const { return inside != outside; }
};

} // namespace futaba
