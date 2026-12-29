#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <vector>
#include <cuda_runtime.h>
#include "cuda_check.h"
#include "bsdf.cuh"
#include "normal_map.cuh"
#include "bump_map.cuh"
#include "distribution.cuh"
#include "emitter.cuh"
#include "material.cuh"
#include "medium.cuh"
#include "mesh.cuh"
#include "instance.cuh"
#include "optix_accel.cuh"
#include "bvh.cuh"
#include "sampler.cuh"
#include "image_texture.cuh"
#include "texture.cuh"
#include "triangle.cuh"

#include "light_sampler.cuh"

namespace futaba {

// The scene on the GPU. The pointers are device memory: the struct is passed
// to kernels by value, while set*() and clear() run on the CPU.
struct Scene {

    // Vertices and faces in object space, grouped by mesh
    Point3f*    vertexPositions = nullptr;
    Vector3f*   vertexNormals   = nullptr;
    Point2f*    vertexTexcoords = nullptr;
    uint32_t    vertexCount     = 0;
    Vector3i*   faces           = nullptr;
    uint32_t    faceCount       = 0;

    // Each mesh is a range of vertices and a range of faces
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
    bool        hasPassThrough = false;   // some material is null or masked

    // Surfaces a ray may pass straight through (null interfaces, masks, medium boundaries)
    static constexpr int maxCrossings = 256;

    Emitter*    emitters      = nullptr;
    uint32_t    emitterCount  = 0;

    Medium*     media         = nullptr;
    uint32_t    mediumCount   = 0;
    Color3f*    blackbody     = nullptr;   // colour tables of emissive grid media (see BlackbodyEmission)

    // Which light NEE picks, and which envmap pixel
    LightSampler lightSampler;
    DiscreteDistribution2D envmapDist;

    // Index into emitters of the environment light (envmap or constant), or -1
    int         environmentId = -1;

    Texture*    textures      = nullptr;
    uint32_t    textureCount  = 0;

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
        return evalTexture(textures[textureId], uv);
    }

    // Null surfaces always let the ray through. As in Mitsuba's mask, a masked surface lets it
    // through with probability 1 - opacity, and otherwise scatters with the wrapped BSDF.
    HD bool passesThrough(const SurfaceInteraction& si, Sampler& sampler) const {
        const Material& m = material(si);
        if (m.type == BSDF_ID_NULL)
            return true;
        if (!m.hasMask())
            return false;
        const float opacity = m.opacityTex >= 0 ? texture(m.opacityTex, si.uv).x : m.opacity;
        return sampler.next1D() >= opacity;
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

    HD float textureOrValue(int textureId, float value, const Point2f& uv) const {
        return textureId >= 0 ? texture(textureId, uv).x : value;
    }

    HD PrincipledParams principledParams(const Material& m, const Point2f& uv) const {
        PrincipledParams p;
        p.metallic       = textureOrValue(m.metallicTex, m.metallic, uv);
        p.roughness      = textureOrValue(m.roughnessTex, m.roughness, uv);
        p.anisotropic    = textureOrValue(m.anisotropicTex, m.anisotropic, uv);
        p.specTint       = textureOrValue(m.specTintTex, m.specTint, uv);
        p.specTrans      = textureOrValue(m.specTransTex, m.specTrans, uv);
        p.sheen          = textureOrValue(m.sheenTex, m.sheen, uv);
        p.sheenTint      = textureOrValue(m.sheenTintTex, m.sheenTint, uv);
        p.flatness       = textureOrValue(m.flatnessTex, m.flatness, uv);
        p.clearcoat      = textureOrValue(m.clearcoatTex, m.clearcoat, uv);
        p.clearcoatGloss = textureOrValue(m.clearcoatGlossTex, m.clearcoatGloss, uv);
        return p;
    }

    // The BSDF at si: the hit's material with its textures looked up.
    // BSDF types without a model yet are built as diffuse.
    HD BSDF bsdf(const SurfaceInteraction& si) const {
        const Material& m = material(si);
        BSDF b;
        b.frame = si.frame;

        // A normal or bump map replaces the shading frame of si
        if (m.normalTex >= 0)
            b.frame = normalMapFrame(si, texture(m.normalTex, si.uv));
        if (m.bumpTex >= 0)
            b.frame = bumpMapFrame(si, textures[m.bumpTex], m.bumpScale);

        b.type                = m.type;
        b.twoSided            = m.twoSided;
        b.material            = &m;
        b.albedo              = albedo(si);
        b.specularReflectance = specular(si);

        b.specularTransmittance = m.transmissionTex >= 0 ? texture(m.transmissionTex, si.uv) : m.specularTransmittance;
        b.alphaU = m.alphaTex >= 0 ? texture(m.alphaTex, si.uv).x : m.alphaU;
        b.alphaV = m.alphaTex >= 0 ? b.alphaU : m.alphaV;
        if (m.type == BSDF_ID_PRINCIPLED)
            b.principledParams = principledParams(m, si.uv);

        // With equal IORs refraction goes straight through, which the rough model cannot sample
        if (m.type == BSDF_ID_ROUGH_DIELECTRIC && m.intIOR == m.extIOR)
            b.type = BSDF_ID_DIELECTRIC;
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

    HD MeshBuffers meshBuffers() const {
        return MeshBuffers{ vertexPositions, vertexNormals, vertexTexcoords, faces };
    }

    HD EmitterContext emitterContext() const {
        return EmitterContext{ meshBuffers(), meshes, instances, textures, &envmapDist };
    }

    // Radiance emitted by light id at the hit point si
    HD Color3f evalLight(int id, const SurfaceInteraction& si) const {
        return emitters[id].eval(si, emitterContext());
    }

    // Solid-angle pdf that sampleLight from ref, with the same n, picks the light point si
    HD float pdfLight(int id, const Point3f& ref, const Normal3f& n, const SurfaceInteraction& si) const {
        // p(emitter) * p(y | emitter)
        return lightSampler.pmf(ref, n, id, si.prim_id) *
               emitters[id].pdf(ref, si, emitterContext(), lightSampler.choosesTriangle());
    }

    // n is the shading normal at ref, zero inside a medium
    HD EmitterSample sampleLight(const Point3f& ref, const Normal3f& n, float u1, const Point2f& u2) const {
        const LightSample ls = lightSampler.sample(ref, n, u1);
        if (ls.pmf <= 0.f) return EmitterSample{};

        EmitterSample es = emitters[ls.emitterId].sample(ref, u2, emitterContext(), ls.triangleId);
        es.pdf = ls.pmf * es.pdf;
        return es;
    }

    void setGeometry(const MeshBuffers& host, uint32_t vertices, uint32_t faceTotal) {
        upload(vertexPositions, host.vertexPositions, vertices);
        upload(vertexNormals, host.vertexNormals, vertices);
        upload(vertexTexcoords, host.vertexTexcoords, vertices);
        vertexCount = vertices;
        upload(faces, host.faces, faceTotal);
        faceCount = faceTotal;
    }

    void setMaterials(const Material* data, uint32_t count) {
        upload(materials, data, count);
        materialCount = count;
        hasPassThrough = false;
        for (uint32_t i = 0; i < count; ++i)
            hasPassThrough |= data[i].type == BSDF_ID_NULL || data[i].hasMask();
    }

    // One material, copied back from or to the GPU
    Material readMaterial(int id) const {
        Material material;
        CUDA_CHECK(cudaMemcpy(&material, materials + id, sizeof(Material), cudaMemcpyDeviceToHost));
        return material;
    }

    void writeMaterial(int id, const Material& material) {
        CUDA_CHECK(cudaMemcpy(materials + id, &material, sizeof(Material), cudaMemcpyHostToDevice));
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

    // Grid media get their density and majorant textures here; voxels holds the densities of every grid
    void setMedia(const Medium* data, uint32_t count, const float* voxels,
                  const Color3f* blackbodyColours, uint32_t blackbodyCount) {
        upload(blackbody, blackbodyColours, blackbodyCount);

        std::vector<Medium> withTextures(data, data + count);
        for (Medium& medium : withTextures) {
            if (medium.type != MEDIUM_ID_GRID)
                continue;
            const float* gridVoxels = voxels + medium.grid.offset;
            const bool asHalf = fitsHalf(largestVoxel(gridVoxels, medium.grid.resolution));
            medium.grid.texture = createGridTexture(gridVoxels, medium.grid.resolution, cudaFilterModeLinear, asHalf);
            medium.majorants    = createMajorantGrid(gridVoxels, medium.grid.resolution, asHalf);

            BlackbodyEmission& emission = medium.emission;
            if (emission.enabled) {
                const float* temperatures = voxels + emission.temperature.offset;
                const Vector3i& resolution = emission.temperature.resolution;
                emission.temperature.texture = createGridTexture(temperatures, resolution, cudaFilterModeLinear,
                                                                 fitsHalf(largestVoxel(temperatures, resolution)));
                emission.table = blackbody + emission.tableOffset;
            }
        }
        upload(media, withTextures.data(), count);
        mediumCount = count;
    }

    void setEmitters(const Emitter* data, uint32_t count) {
        upload(emitters, data, count);
        emitterCount = count;
        lightSampler.uniform.emitter_count = count;
    }

    // Bitmaps get their texture objects here. Textures of the same image share one array.
    void setTextures(const Texture* data, uint32_t count, const uint32_t* texels) {
        std::vector<Texture> withObjects(data, data + count);
        std::map<uint32_t, cudaArray_t> arrays;   // by the image's offset in texels
        for (Texture& texture : withObjects) {
            if (texture.type != TextureType::Bitmap)
                continue;
            cudaArray_t& array = arrays[texture.offset];
            if (array == nullptr)
                array = createImageArray(texture, texels);
            texture.object = createImageTexture(texture, array);
        }
        upload(textures, withObjects.data(), count);
        textureCount = count;
    }

    void setEmitterDistribution(const DiscreteDistribution1D& hostDist) {
        DiscreteDistribution1D& emitterDist = lightSampler.power.emitterDist;
        emitterDist.count = hostDist.count;
        emitterDist.sum   = hostDist.sum;
        upload(emitterDist.cdf, hostDist.cdf, hostDist.count > 0 ? hostDist.count + 1 : 0);
    }

    void setLightBVH(const BVHLightSampler& host, uint32_t lightCount) {
        BVHLightSampler& bvh = lightSampler.bvh;
        upload(bvh.nodes, host.nodes, host.nodeCount);
        upload(bvh.bitTrails, host.bitTrails, host.nodeCount > 0 ? lightCount : 0);
        upload(bvh.lightOffsets, host.lightOffsets, emitterCount);
        bvh.nodeCount     = host.nodeCount;
        bvh.environmentId = host.environmentId;
    }

    void setEnvmapDistribution(const DiscreteDistribution2D& hostDist) {
        envmapDist.width  = hostDist.width;
        envmapDist.height = hostDist.height;

        upload(envmapDist.marginal,    hostDist.marginal,    hostDist.height + 1);
        upload(envmapDist.conditional, hostDist.conditional, hostDist.height * (hostDist.width + 1));
    }

    void clear() {
        // Geometry
        release(vertexPositions);
        release(vertexNormals);
        release(vertexTexcoords);
        vertexCount = 0;
        release(faces);
        faceCount = 0;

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
        hasPassThrough = false;

        release(emitters);
        emitterCount = 0;

        std::vector<Medium> hostMedia(mediumCount);
        if (mediumCount > 0)
            CUDA_CHECK(cudaMemcpy(hostMedia.data(), media, mediumCount * sizeof(Medium), cudaMemcpyDeviceToHost));
        for (const Medium& medium : hostMedia) {
            releaseGridTexture(medium.grid.texture);
            releaseGridTexture(medium.majorants.texture);
            releaseGridTexture(medium.emission.temperature.texture);
        }
        release(media);
        release(blackbody);
        mediumCount = 0;

        // Light sampling
        release(lightSampler.power.emitterDist.cdf);
        lightSampler.power.emitterDist.count = 0;
        lightSampler.uniform.emitter_count = 0;

        release(lightSampler.bvh.nodes);
        release(lightSampler.bvh.bitTrails);
        release(lightSampler.bvh.lightOffsets);
        lightSampler.bvh = BVHLightSampler();

        release(envmapDist.marginal);
        release(envmapDist.conditional);
        envmapDist.width  = 0;
        envmapDist.height = 0;

        environmentId = -1;

        // Textures
        std::vector<Texture> hostTextures(textureCount);
        if (textureCount > 0)
            CUDA_CHECK(cudaMemcpy(hostTextures.data(), textures, textureCount * sizeof(Texture), cudaMemcpyDeviceToHost));
        std::set<cudaArray_t> arrays;
        for (const Texture& texture : hostTextures) {
            if (texture.object == 0)
                continue;
            cudaResourceDesc resource = {};
            CUDA_CHECK(cudaGetTextureObjectResourceDesc(&resource, texture.object));
            CUDA_CHECK(cudaDestroyTextureObject(texture.object));
            arrays.insert(resource.res.array.array);
        }
        for (cudaArray_t array : arrays)
            CUDA_CHECK(cudaFreeArray(array));
        release(textures);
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
