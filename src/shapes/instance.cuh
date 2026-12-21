#pragma once

#include <cstdint>
#include "types.cuh"
#include "medium.cuh"
#include "mesh.cuh"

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

    // Surface area in world space
    HD float area(const MeshBuffers& buffers, const Mesh& mesh) const {
        float sum = 0.f;
        for (uint32_t i = 0; i < mesh.faceCount; ++i)
            sum += mesh.triangle(buffers, mesh.faceOffset + i).area(toWorld);
        return sum;
    }
};

} // namespace futaba