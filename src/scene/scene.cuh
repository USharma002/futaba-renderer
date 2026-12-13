#pragma once

#include <cstdint>
#include <vector>
#include <cuda_runtime.h>
#include "cuda_check.h"
#include "bsdf.cuh"
#include "distribution.cuh"
#include "emitter.cuh"
#include "material.cuh"
#include "medium.cuh"
#include "mesh.cuh"
#include "instance.cuh"
#include "optix_accel.cuh"
#include "bvh.cuh"
#include "texture.cuh"
#include "triangle.cuh"

namespace futaba {

// The scene on the GPU. The pointers are device memory: the struct is passed
// to kernels by value, while set*() and clear() run on the CPU.
struct Scene {

    // Triangles in object space, grouped by mesh
    Triangle*   triangles     = nullptr;
    uint32_t    triangleCount = 0;

    // Each mesh is a range (triangleStart, triangleCount) of triangles
    Mesh*       meshes        = nullptr;
    uint32_t    meshCount     = 0;

    // Placed meshes, with their transforms to world space
    MeshInstance* instances   = nullptr;
    uint32_t    instanceCount = 0;

    // One BLAS per mesh, in object space, all in one node array
    BVHNode*    blasNodes     = nullptr;
    uint32_t*   blasIndices   = nullptr;
    uint32_t    blasNodeCount = 0;

    Material*   materials     = nullptr;
    uint32_t    materialCount = 0;

    Emitter*    emitters      = nullptr;
    uint32_t    emitterCount  = 0;

    Medium*     media         = nullptr;
    uint32_t    mediumCount   = 0;
    int         cameraMedium  = -1;

    // Which light NEE picks, and which envmap pixel
    DiscreteDistribution1D emitterDist;
    DiscreteDistribution2D envmapDist;

    // Index into emitters of the environment light (envmap or constant), or -1
    int         environmentId = -1;

    Texture*    textures      = nullptr;
    uint32_t    textureCount  = 0;

    uint32_t*   texels        = nullptr;

    OptixAccel optix;
    BVH tlas;

    bool        use_vertex_normals = false;

    // Closest hit within [t_min, t_max]. Defined in scene_trace.cuh, which only
    // the OptiX programs include.
    __device__ bool intersect(const Ray& ray, float t_min, float t_max, SurfaceInteraction& rec) const;

    // True if anything blocks the ray before tmax (shadow rays)
    __device__ bool occluded(const Ray& ray, float tmax) const;

    // software BVH for the Heatmap (was initially used before OptiX)
    __device__ bool intersectBVH(const Ray& ray, SurfaceInteraction& si, TraversalStats* stats = nullptr) const;
    __device__ bool intersectInstance(uint32_t id, const Ray& worldRay, float& closest,
                            SurfaceInteraction& objectHit, TraversalStats* stats) const;

    HD const Material& material(const SurfaceInteraction& si) const {
        return materials[si.material_id];
    }

    HD Color3f texture(int textureId, const Point2f& uv) const {
        return evalTexture(textures[textureId], texels, uv);
    }

    // Diffuse reflectance (or tint) of the hit's material at si.uv
    HD Color3f albedo(const SurfaceInteraction& si) const {
        const Material& m = material(si);

        // If there is a texture, return that, otherwise the stored albedo
        return m.albedoTex >= 0 ? texture(m.albedoTex, si.uv) : m.albedo;
    }

    // Specular reflectance of the hit's material at si.uv
    HD Color3f specular(const SurfaceInteraction& si) const {
        const Material& m = material(si);

        // If there is a texture, return that, otherwise the stored specular reflectance
        return m.specularTex >= 0 ? texture(m.specularTex, si.uv) : m.specularReflectance;
    }

    // The BSDF at si: the hit's material with its textures looked up.
    // BSDF types without a model yet are built as diffuse.
    HD BSDF bsdf(const SurfaceInteraction& si) const {
        const Material& m = material(si);
        BSDF b;
        b.frame = si.frame;

        // If there is a normal map, its normal replaces the shading normal of si
        if (m.normalTex >= 0) {
            Color3f c = texture(m.normalTex, si.uv);                     // rgb in [0, 1]
            Vector3f d = 2.f * c - 1.f;                                  // [-1, 1], in the surface's axes
            Vector3f n = normalize(si.frame.to_world(d));                // s*x + t*y + n*z
            b.frame = Frame(n, si.dpdu);                                 // new normal, s still along u
        }

        // If there is a bump map, the shading frame follows the bumped normal
        if (m.bumpTex >= 0) {
            // Height gradient by central differences, one texel apart
            const Texture& t = textures[m.bumpTex];

            // One texel as a step in uv, so the differences below sample neighbouring texels
            const float du = t.width  > 0 ? 1.f / (t.width  * fabsf(t.uvScale.x)) : 1e-3f;
            const float dv = t.height > 0 ? 1.f / (t.height * fabsf(t.uvScale.y)) : 1e-3f;

            // Slope of the height map along u and along v
            const float dhdu = (getLuminance(texture(m.bumpTex, Point2f(si.uv.x + du, si.uv.y))) -
                                getLuminance(texture(m.bumpTex, Point2f(si.uv.x - du, si.uv.y)))) / (2.f * du);
            const float dhdv = (getLuminance(texture(m.bumpTex, Point2f(si.uv.x, si.uv.y + dv))) -
                                getLuminance(texture(m.bumpTex, Point2f(si.uv.x, si.uv.y - dv)))) / (2.f * dv);

            // Tangents of the bumped surface p' = p + h n, in world space (the h dn/du term dropped)
            const Vector3f n0   = si.frame.n;
            const Vector3f dpdu = si.dpdu + n0 * (m.bumpScale * dhdu - dot(n0, si.dpdu));
            const Vector3f dpdv = si.dpdv + n0 * (m.bumpScale * dhdv - dot(n0, si.dpdv));

            // New normal: perpendicular to both tangents, on the same side as n0
            Vector3f n = cross(dpdu, dpdv);
            if (dot(n, n) > 0.f) {
                n = normalize(n);
                if (dot(n, n0) < 0.f) n = -n;
                b.frame = Frame(n, dpdu);
            }
        }

        b.type                = m.type;
        b.twoSided            = m.twoSided;
        b.material            = &m;
        b.albedo              = albedo(si);
        b.specularReflectance = specular(si);
        return b;
    }

    // Index of the light attached to the hit instance, or -1
    HD int emitterIdAt(const SurfaceInteraction& si) const {
        if (si.shape_id < 0 || (uint32_t)si.shape_id >= instanceCount)
            return -1;
        const int id = instances[si.shape_id].emitterId;
        if (id < 0 || (uint32_t)id >= emitterCount)
            return -1;

        return id;
    }

    HD EmitterContext emitterContext() const {
        return EmitterContext{ triangles, meshes, instances, textures, texels, &envmapDist };
    }

    // Radiance emitted by light id at the hit point si
    HD Color3f evalLight(int id, const SurfaceInteraction& si) const {
        return emitters[id].eval(si, emitterContext());
    }

    // Solid-angle pdf that sampleLight from ref picks the light point si
    HD float pdfLight(int id, const Point3f& ref, const SurfaceInteraction& si) const {
        // p(emitter) * p(y | emitter)
        return emitterDist.pmf(id) * emitters[id].pdf(ref, si, emitterContext());
    }

    HD EmitterSample sampleLight(const Point3f& ref, float u1, const Point2f& u2) const {
        if (emitterDist.count == 0) return EmitterSample{};

        float pmf;
        uint32_t emitterId = emitterDist.sample(u1, pmf);
        if (pmf <= 0.f) return EmitterSample{};

        EmitterSample ls = emitters[emitterId].sample(ref, u2, emitterContext());

        // p(emitter) * p(y | emitter)
        ls.pdf = pmf * ls.pdf;
        return ls;
    }

    void setTriangles(const Triangle* data, uint32_t count) {
        upload(triangles, data, count);
        triangleCount = count;
    }

    void setMaterials(const Material* data, uint32_t count) {
        upload(materials, data, count);
        materialCount = count;
    }

    void setMeshes(const Mesh* data, uint32_t count) {
        upload(meshes, data, count);
        meshCount = count;
    }

    void setInstances(const MeshInstance* data, uint32_t count) {
        upload(instances, data, count);
        instanceCount = count;
    }

    void setBLASNodes(const BVHNode* data, uint32_t count) {
        upload(blasNodes, data, count);
        blasNodeCount = count;
    }

    void setBLASIndices(const uint32_t* data, uint32_t count) {
        upload(blasIndices, data, count);
    }

    void setTLAS(const BVH& host, uint32_t indexCount) {
        upload(tlas.nodes, host.nodes, host.nodeCount);
        upload(tlas.indices, host.indices, indexCount);
        tlas.nodeCount = host.nodeCount;
    }

    void setMedia(const Medium* data, uint32_t count) {
        upload(media, data, count);
        mediumCount = count;
    }

    void setEmitters(const Emitter* data, uint32_t count) {
        upload(emitters, data, count);
        emitterCount = count;
    }

    void setTextures(const Texture* data, uint32_t count, const uint32_t* pixels, uint32_t pixelCount) {
        upload(textures, data, count);
        upload(texels, pixels, pixelCount);
        textureCount = count;
    }

    void setEmitterDistribution(const DiscreteDistribution1D& hostDist) {
        emitterDist.count = hostDist.count;
        emitterDist.sum   = hostDist.sum;
        upload(emitterDist.cdf, hostDist.cdf, hostDist.count > 0 ? hostDist.count + 1 : 0);
    }

    void setEnvmapDistribution(const DiscreteDistribution2D& hostDist) {
        envmapDist.width  = hostDist.width;
        envmapDist.height = hostDist.height;

        upload(envmapDist.marginal,    hostDist.marginal,    hostDist.height + 1);
        upload(envmapDist.conditional, hostDist.conditional, hostDist.height * (hostDist.width + 1));
    }

    void clear() {
        // Geometry
        release(triangles);
        triangleCount = 0;

        release(meshes);
        meshCount = 0;

        release(instances);
        instanceCount = 0;

        release(blasNodes);
        release(blasIndices);
        blasNodeCount = 0;

        // Materials, lights and media
        release(materials);
        materialCount = 0;

        release(emitters);
        emitterCount = 0;

        release(media);
        mediumCount  = 0;
        cameraMedium = -1;

        // Light sampling
        release(emitterDist.cdf);
        emitterDist.count = 0;

        release(envmapDist.marginal);
        release(envmapDist.conditional);
        envmapDist.width  = 0;
        envmapDist.height = 0;

        environmentId = -1;

        // Textures
        release(textures);
        release(texels);
        textureCount = 0;

        // Acceleration structures
        optix.release();

        release(tlas.nodes);
        release(tlas.indices);
        tlas.nodeCount = 0;
    }

private:
    template <typename T>
    static void upload(T*& dst, const T* src, uint32_t count) {
        release(dst);
        if (count == 0)
            return;
        CUDA_CHECK(cudaMalloc(&dst, count * sizeof(T)));
        CUDA_CHECK(cudaMemcpy(dst, src, count * sizeof(T), cudaMemcpyHostToDevice));
    }

    template <typename T>
    static void release(T*& ptr) {
        if (ptr != nullptr)
            CUDA_CHECK(cudaFree(ptr));
        ptr = nullptr;
    }
};

} // namespace futaba
