#pragma once

#include "renderer.h"

namespace futaba {

// Everything one OptiX launch needs, copied to constant memory each frame.
struct FrameParams {
    Scene             scene;
    PerspectiveCamera camera;
    RenderSettings    settings;
    Color3f*          accumulation;
    Color3f*          albedoAccumulation;   // denoiser guides, written only when denoising
    Color3f*          normalAccumulation;
    uchar4*           display;
    int               width;
    int               height;
    int               sampleIndex;
    unsigned int      seed;
    int*              pickedMaterial;       // set only by pickMaterial()
    Point2f           pickPosition;
};

} // namespace futaba
