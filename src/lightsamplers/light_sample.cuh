#pragma once

#include "types.cuh"
#include "common.cuh"

namespace futaba{

struct LightSample{
    int   emitterId  = -1;
    int   triangleId = -1;    // index into the faces, or -1 to let the emitter choose
    float pmf        = 0.f;
};

}
