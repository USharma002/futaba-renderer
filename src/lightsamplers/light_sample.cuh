#pragma once

#include "types.cuh"
#include "common.cuh"

namespace futaba{

struct LightSample{
    int   emitterId = -1;
    float pmf       = 0.f;
};

}
