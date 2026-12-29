#pragma once

#include <vector_types.h>
#include "hdrfilm.cuh"
#include "perspective.cuh"
#include "scene.cuh"
#include "tonemap.cuh"
#include "light_sampler.cuh"

namespace futaba {

enum class IntegratorType : int {
    Path       = 0,
    Phong      = 1,
    AO         = 2,
    Normals    = 3,
    Albedo     = 4,
    Depth      = 5,
    Primitives = 6,
    Heatmap    = 7,
    VolPath    = 8,
};

struct RenderSettings {
    IntegratorType integrator     = IntegratorType::Normals;
    LightSamplerType lightSampler = LightSamplerType::Power;

    int            maxDepth       = 5;
    int            rrDepth        = 5;
    bool           antialiasing   = true;
    bool           nee            = true;
    bool           vertexNormals  = true;
    TonemapType    tonemap        = TonemapType::None;
    bool           denoise        = false;
    bool           accumulate     = true;
};

// Adds one sample per pixel to `film` and writes the tonemapped average
// to `display` when supplied (width * height RGBA8 pixels in device memory).
void renderFrame(const Scene&            scene,
                 const PerspectiveCamera& camera,
                 const RenderSettings&    settings,
                 HDRFilm&                 film,
                 uchar4*                  display);

// Material id of the first surface seen at position (0 to 1, from the top left), -1 for none
int pickMaterial(const Scene& scene, const PerspectiveCamera& camera, const RenderSettings& settings,
                 const Point2f& position);

} // namespace futaba
