#pragma once

#include <optix_device.h>
#include "scene.cuh"

namespace futaba {

// The ray in instance inst's object space. Not normalized, so t is the same in both spaces.
__device__ inline Ray toObjectRay(const MeshInstance& inst, const Ray& worldRay) {
    Ray ray = worldRay;
    ray.o = inst.toObject * worldRay.o;
    ray.d = inst.toObject * worldRay.d;
    ray.update();
    return ray;
}

// Moves an object-space hit on instance id to world space and sets its instance and material.
// Normals use the inverse transpose of toWorld.
__device__ inline void hitToWorld(const Scene& scene, uint32_t id, const Ray& worldRay,
                                  SurfaceInteraction& si) {
    const MeshInstance& inst = scene.instances[id];
    const Matrix4f normalToWorld = inst.toObject.transpose();
    const Vector3f shadingN = normalize(normalToWorld * si.frame.n);

    si.p    = inst.toWorld * si.p;
    si.wo   = -worldRay.d;
    si.n    = normalize(normalToWorld * si.n);
    si.dpdu = inst.toWorld * si.dpdu;
    si.dpdv = inst.toWorld * si.dpdv;
    si.frame = scene.meshes[inst.meshId].hasVertexTexcoords ? Frame(shadingN, si.dpdu) : Frame(shadingN);

    si.shape_id    = (int)id;
    si.material_id = inst.materialId;
}

__device__ inline bool Scene::intersect(const Ray& ray, float t_min, float t_max,
                                        SurfaceInteraction& rec) const {
    unsigned int t = 0, prim = 0xffffffffu, u = 0, v = 0, id = 0;
    optixTrace((OptixTraversableHandle)optix.handle,
               make_float3(ray.o.x, ray.o.y, ray.o.z),
               make_float3(ray.d.x, ray.d.y, ray.d.z),
               t_min, fminf(t_max, 1e30f), 0.f,
               OptixVisibilityMask(255), OPTIX_RAY_FLAG_DISABLE_ANYHIT,
               0, 1, 0, prim, t, u, v, id);
    if (prim == 0xffffffffu)
        return false;

    // prim is the index within the instance's mesh
    const Mesh& mesh = meshes[instances[id].meshId];
    const uint32_t global = mesh.faceOffset + prim;
    mesh.triangle(meshBuffers(), global).fillHit(toObjectRay(instances[id], ray), __uint_as_float(t),
                                                 __uint_as_float(u), __uint_as_float(v), rec, use_vertex_normals);
    rec.prim_id = (int)global;
    hitToWorld(*this, id, ray, rec);
    return true;
}

__device__ inline bool Scene::occluded(const Ray& ray, float tmax) const {
    unsigned int prim = 0;
    optixTrace((OptixTraversableHandle)optix.handle,
               make_float3(ray.o.x, ray.o.y, ray.o.z),
               make_float3(ray.d.x, ray.d.y, ray.d.z),
               ray.mint, fminf(tmax, 1e30f), 0.f,
               OptixVisibilityMask(255),
               OPTIX_RAY_FLAG_DISABLE_ANYHIT | OPTIX_RAY_FLAG_TERMINATE_ON_FIRST_HIT |
               OPTIX_RAY_FLAG_DISABLE_CLOSESTHIT,
               0, 1, 0, prim);
    return prim != 0xffffffffu;
}

// Walks instance id's BLAS with the ray moved into object space. On a hit closer than
// closest, fills objectHit in object space, lowers closest and returns true.
__device__ inline bool Scene::intersectInstance(uint32_t id, const Ray& worldRay, float& closest,
                                                SurfaceInteraction& objectHit, TraversalStats* stats) const {
    const MeshInstance& inst = instances[id];
    const Mesh& mesh = meshes[inst.meshId];
    if (mesh.faceCount == 0)
        return false;

    const Ray ray = toObjectRay(inst, worldRay);
    const MeshBuffers buffers = meshBuffers();

    bool hit = false;
    SurfaceInteraction candidate;

    uint32_t stack[64];
    int stackCount = 0;
    stack[stackCount++] = mesh.bvhStart;

    while (stackCount > 0) {
        BVHNode node = blasNodes[stack[--stackCount]];
        if (stats) stats->nodeVisits += 1;

        if (!node.aabb.intersect(ray, ray.mint, closest))
            continue;

        if (node.isLeaf()) {
            for (uint32_t i = node.firstTriIndex; i < node.firstTriIndex + node.triCount; i++) {
                const uint32_t prim = blasIndices[i];
                if (stats) stats->triTests += 1;
                if (mesh.triangle(buffers, prim).intersect(ray, ray.mint, closest, candidate, use_vertex_normals)) {
                    hit = true;
                    closest = candidate.t;
                    objectHit = candidate;
                    objectHit.prim_id = (int)prim;
                }
            }
        } else {
            stack[stackCount++] = node.leftNode;
            stack[stackCount++] = node.leftNode + 1;
        }
    }
    return hit;
}

__device__ inline bool Scene::intersectBVH(const Ray& ray, SurfaceInteraction& si, TraversalStats* stats) const {
    if (tlas.nodeCount == 0)
        return false;

    float closest = ray.maxt;
    int hitInstance = -1;
    SurfaceInteraction objectHit;

    uint32_t stack[64];
    int stackCount = 0;
    stack[stackCount++] = 0;

    while (stackCount > 0) {
        BVHNode node = tlas.nodes[stack[--stackCount]];
        if (stats) stats->nodeVisits += 1;

        if (!node.aabb.intersect(ray, ray.mint, closest))
            continue;

        if (node.isLeaf()) {
            for (uint32_t i = node.firstTriIndex; i < node.firstTriIndex + node.triCount; i++) {
                const uint32_t id = tlas.indices[i];
                if (intersectInstance(id, ray, closest, objectHit, stats))
                    hitInstance = (int)id;
            }
        } else {
            stack[stackCount++] = node.leftNode;
            stack[stackCount++] = node.leftNode + 1;
        }
    }

    if (hitInstance < 0)
        return false;

    si = objectHit;
    hitToWorld(*this, (uint32_t)hitInstance, ray, si);
    return true;
}

} // namespace futaba
