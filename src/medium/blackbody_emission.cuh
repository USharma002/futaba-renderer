#pragma once

#include "types.cuh"
#include "density_grid.cuh"

namespace futaba {

// Blackbody emission from a temperature grid, coloured by a table from 0 K to the hottest voxel
struct BlackbodyEmission {
    bool        enabled           = false;
    DensityGrid temperature;
    float       scale             = 1.f;
    float       temperatureOffset = 0.f;
    float       temperatureScale  = 1.f;

    const Color3f* table          = nullptr;   // set on upload
    uint32_t       tableOffset    = 0;         // into LoadedScene::blackbody
    int            tableSize      = 0;
    float          tableMaxKelvin = 0.f;

    HD Color3f radiance(const Point3f& p) const {
        const float kelvin = (temperature.density(p) - temperatureOffset) * temperatureScale;
        if (kelvin <= 100.f)
            return Color3f(0.f);

        const float position = fminf(kelvin / tableMaxKelvin, 1.f) * (float)(tableSize - 1);
        const int   below    = (int)position < tableSize - 2 ? (int)position : tableSize - 2;
        const float t        = position - (float)below;
        const Color3f colour = table[below] * (1.f - t) + table[below + 1] * t;
        return colour * scale;
    }
};

} // namespace futaba
