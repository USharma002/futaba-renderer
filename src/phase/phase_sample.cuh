
#pragma once

#include "types.cuh"

namespace futaba{

struct PhaseFunctionSample {
    Color3f p;    // p value of phase function, per colour channel
    Vector3f wi;  // sampled direction 
    float pdf;    // pdf of sampled direction
};

}