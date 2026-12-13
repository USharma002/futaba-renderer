#pragma once

#include "perspective.cuh"

struct NVGcontext;

namespace futaba {

// Draws the world X/Y/Z axes as seen from `camera`, in the top-right corner.
void drawAxisGizmo(NVGcontext* vg, const PerspectiveCamera& camera, int windowWidth);

} // namespace futaba
