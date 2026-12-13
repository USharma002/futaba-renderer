#pragma once

namespace futaba {

struct FrameParams;

// Renders one frame through the OptiX pipeline (optix_programs.cu), using
// scene.optix for ray queries. Returns false if the pipeline is unavailable.
bool launchOptix(const FrameParams& params);

} // namespace futaba
