#pragma once

#include <cstdint>

namespace futaba {

// One triangle mesh in object space. Its triangles are stored contiguously in
// Scene::triangles, and MeshInstance::meshId points back here.
struct Mesh {
    uint32_t triangleStart;
    uint32_t triangleCount;
    uint32_t bvhStart;      // root of this mesh's BLAS in Scene::blasNodes
};

} // namespace futaba
