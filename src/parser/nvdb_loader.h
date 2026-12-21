#pragma once

#include <string>
#include <vector>
#include "types.cuh"

namespace futaba {

struct DenseVolume {
    Vector3i           resolution = Vector3i(0, 0, 0);
    Matrix4f           gridToWorld;
    std::vector<float> values;
};

DenseVolume loadNanoVDB(const std::string& path, const std::string& gridName);

} // namespace futaba
