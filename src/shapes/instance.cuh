#pragma once

#include <cstdint>
#include "types.cuh"
#include "medium.cuh"

namespace futaba {

// Reppresents one instance of scene::Mesh in the scene
// Many to one mapping with many instance of one mesh
struct MeshInstance {
    uint32_t meshId;
    int      materialId;      // was Triangle::material_id
    int      emitterId = -1;  // -1 if not a light

    MediumInterface medium;

    Matrix4f toWorld;
    Matrix4f toObject;        // inverse of toWorld
};

} // namespace futaba