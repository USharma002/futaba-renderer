#pragma once

#include <cstdint>
#include "triangle.cuh"
#include "aabb.cuh"

namespace futaba {

// Vertices and faces of every mesh. vertexNormals and vertexTexcoords have an entry per
// vertex, unused for meshes without them.
struct MeshBuffers {
    const Point3f*  vertexPositions = nullptr;
    const Vector3f* vertexNormals   = nullptr;
    const Point2f*  vertexTexcoords = nullptr;
    const Vector3i* faces           = nullptr;   // vertex indices local to the face's mesh
};

// One triangle mesh in object space: a range of vertices and a range of faces in
// MeshBuffers. MeshInstance::meshId points back here.
struct Mesh {
    uint32_t vertexOffset;
    uint32_t vertexCount;

    uint32_t faceOffset;
    uint32_t faceCount;

    bool     hasVertexNormals;
    bool     hasVertexTexcoords;

    uint32_t bvhStart;      // root of this mesh's BLAS in Scene::blasNodes

    // The triangle of face, an index into buffers.faces
    HD Triangle triangle(const MeshBuffers& buffers, uint32_t face) const {
        const Vector3i f = buffers.faces[face];
        const uint32_t a = vertexOffset + f.x;
        const uint32_t b = vertexOffset + f.y;
        const uint32_t c = vertexOffset + f.z;

        Triangle tri;
        tri.p0 = buffers.vertexPositions[a];
        tri.p1 = buffers.vertexPositions[b];
        tri.p2 = buffers.vertexPositions[c];

        tri.has_normals = hasVertexNormals;
        if (hasVertexNormals) {
            tri.n0 = buffers.vertexNormals[a];
            tri.n1 = buffers.vertexNormals[b];
            tri.n2 = buffers.vertexNormals[c];
        }

        tri.has_uvs = hasVertexTexcoords;
        if (hasVertexTexcoords) {
            tri.uv0 = buffers.vertexTexcoords[a];
            tri.uv1 = buffers.vertexTexcoords[b];
            tri.uv2 = buffers.vertexTexcoords[c];
        }
        return tri;
    }

    // Surface area in object space
    HD float area(const MeshBuffers& buffers) const {
        float sum = 0.f;
        for (uint32_t i = 0; i < faceCount; ++i)
            sum += triangle(buffers, faceOffset + i).area();
        return sum;
    }

    // Bounds in object space
    AABB bounds(const MeshBuffers& buffers) const {
        AABB box;
        for (uint32_t i = 0; i < vertexCount; ++i)
            box.expand(buffers.vertexPositions[vertexOffset + i]);
        return box;
    }
};

} // namespace futaba
