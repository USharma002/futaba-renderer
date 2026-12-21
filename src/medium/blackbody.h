#pragma once

#include "types.cuh"

namespace futaba {

// Linear sRGB, spectrum normalised to 1 at its peak as in pbrt-v4
Color3f blackbodyColour(float kelvin);

} // namespace futaba
