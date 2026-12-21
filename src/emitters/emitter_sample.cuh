#pragma once

#include <cstdint>
#include "types.cuh"
#include "texture.cuh"
#include "distribution.cuh"
#include "triangle.cuh"
#include "mesh.cuh"
#include "instance.cuh"

namespace futaba{

struct EmitterContext {
    MeshBuffers                   buffers;      // object space vertices and faces
    const Mesh*                   meshes;       // Mesh object pointing to triangles
    const MeshInstance*           instances;    // Instance defining the Instance properties
    const Texture*                textures;     // Texture list
    const uint32_t*               texels;       // Actual texels for textures
    const DiscreteDistribution2D* envmapDist;   // over the envmap's pixels, row 0 at the top
};

struct EmitterSample {
    Point3f  p;
    Normal3f n;
    Vector3f wi;
    float    dist  = 0.f;
    float    pdf   = 0.f;
    Color3f  value = Color3f(0.f);

    bool isDelta = false;
    HD bool is_valid() const { return pdf > 0.f; }
};

}