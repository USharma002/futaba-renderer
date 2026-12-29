#include "scene_loader.h"
#include "bvh.cuh"
#include "light_bvh.cuh"
#include <cmath>

namespace futaba {

// World-space bounds of every instance's triangles
AABB computeSceneBounds(const LoadedScene& s) {
    std::vector<AABB> meshBounds;
    for (const Mesh& mesh : s.meshes)
        meshBounds.push_back(mesh.bounds(s.meshBuffers()));

    AABB box;
    for (const MeshInstance& inst : s.instances)
        box.expand(meshBounds[inst.meshId].transformed(inst.toWorld));
    return box;
}

// Half the diagonal of the scene bounds; the envmap places its light samples beyond it
float computeSceneRadius(const LoadedScene& s) {
    const AABB box = computeSceneBounds(s);
    if (box.isEmpty())
        return 1.f;
    return fmaxf(0.5f * length(box.max - box.min), 1e-3f);
}

// NEE picks lights in proportion to their power
static void uploadEmitterDistribution(const LoadedScene& s, const std::vector<Emitter>& emitters, Scene& scene) {
    const EmitterContext ctx{ s.meshBuffers(), s.meshes.data(), s.instances.data(),
                              s.textures.data(), nullptr };
    std::vector<float> weights(emitters.size());

    for (size_t i = 0; i < weights.size(); ++i)
        weights[i] = emitters[i].power(ctx);

    DiscreteDistribution1D dist;
    dist.build(weights.data(), (uint32_t)weights.size());
    scene.setEmitterDistribution(dist);
    delete[] dist.cdf;
}

// Envmap pixels weighted by luminance and the solid angle they cover (sin theta)
static void uploadEnvmapDistribution(const LoadedScene& s, Scene& scene) {
    if (s.environmentId < 0 || s.emitters[s.environmentId].type != EmitterType::Envmap)
        return;

    const Texture& image = s.textures[s.emitters[s.environmentId].envmap.textureId];
    std::vector<float> weights((size_t)image.width * image.height);
    for (int row = 0; row < image.height; ++row) {
        const float sinTheta = sinf(((float)row + 0.5f) / image.height * (float)M_PI);
        for (int column = 0; column < image.width; ++column)
            weights[(size_t)row * image.width + column] = getLuminance(texelAt(image, s.texels.data(), column, row)) * sinTheta;
    }

    DiscreteDistribution2D dist;
    dist.build(weights.data(), (uint32_t)image.width, (uint32_t)image.height);
    scene.setEnvmapDistribution(dist);

    delete[] dist.marginal;
    delete[] dist.conditional;
}

// One BLAS per mesh, all stored in one node array, and a TLAS over the instances.
// Only the heatmap integrator traverses these; rendering uses OptiX.
static void uploadBVH(const LoadedScene& s, Scene& scene) {
    std::vector<BVHNode> blasNodes;
    std::vector<uint32_t> blasIndices;
    std::vector<Mesh> meshes = s.meshes;   // copy, to fill bvhStart

    for (Mesh& mesh : meshes) {
        if (mesh.faceCount == 0)
            continue;

        std::vector<Triangle> triangles(mesh.faceCount);
        for (uint32_t i = 0; i < mesh.faceCount; i++)
            triangles[i] = mesh.triangle(s.meshBuffers(), mesh.faceOffset + i);

        BVH bvh;
        bvh.buildBVH(triangles.data(), mesh.faceCount);
        mesh.bvhStart = (uint32_t)blasNodes.size();

        // The BVH was built with indices local to this mesh; make them index the shared arrays
        for (uint32_t i = 0; i < bvh.nodeCount; i++) {
            bvh.nodes[i].leftNode += mesh.bvhStart;
            bvh.nodes[i].firstTriIndex += mesh.faceOffset;
        }

        for (uint32_t i = 0; i < mesh.faceCount; i++)
            bvh.indices[i] += mesh.faceOffset;

        blasNodes.insert(blasNodes.end(), bvh.nodes, bvh.nodes + bvh.nodeCount);
        blasIndices.insert(blasIndices.end(), bvh.indices, bvh.indices + mesh.faceCount);

        delete[] bvh.nodes;
        delete[] bvh.indices;
    }

    scene.setMeshes(meshes.data(), (uint32_t)meshes.size());
    scene.setBLASNodes(blasNodes.data(), (uint32_t)blasNodes.size());
    scene.setBLASIndices(blasIndices.data(), (uint32_t)blasIndices.size());

    // Each instance's BLAS root box moved to world space; a mesh without triangles gets a point box
    std::vector<AABB> boxes(s.instances.size());
    std::vector<Point3f> centroids(s.instances.size());
    for (size_t i = 0; i < s.instances.size(); ++i) {
        const MeshInstance& inst = s.instances[i];
        const Mesh& mesh = meshes[inst.meshId];
        if (mesh.faceCount == 0)
            boxes[i].expand(inst.toWorld * Point3f(0.f));
        else
            boxes[i] = blasNodes[mesh.bvhStart].aabb.transformed(inst.toWorld);
        centroids[i] = boxes[i].centroid();
    }

    BVH tlas;
    if (!boxes.empty())
        tlas.build(boxes.data(), centroids.data(), (uint32_t)boxes.size());
    scene.setTLAS(tlas, (uint32_t)boxes.size());

    delete[] tlas.nodes;
    delete[] tlas.indices;
}

static void uploadLightBVH(const LoadedScene& s, Scene& scene) {
    std::vector<LightBounds> lights;
    std::vector<int> lightOffsets(s.emitters.size());
    const EmitterContext ctx{ s.meshBuffers(), s.meshes.data(), s.instances.data(),
                            s.textures.data(), nullptr };

    for (size_t emitterId = 0; emitterId < s.emitters.size(); ++emitterId) {
        const Emitter& emitter = s.emitters[emitterId];

        if (emitter.type == EmitterType::Area) {
            const Mesh& mesh = s.meshes[s.instances[emitter.area.instanceId].meshId];

            lightOffsets[emitterId] = (int)lights.size() - (int)mesh.faceOffset;

            for (uint32_t i = 0; i < mesh.faceCount; ++i) {
                const int triangleId = (int)(mesh.faceOffset + i);

                LightBounds lb = emitter.area.bounds(triangleId, ctx);
                lb.emitterId   = (int)emitterId;
                lights.push_back(lb);
            }
        }

        if (emitter.type == EmitterType::Point) {
            LightBounds lb = emitter.point.bounds(ctx);
            lb.emitterId   = (int)emitterId;
            lights.push_back(lb);
        }

        if (emitter.type == EmitterType::Spot) {
            LightBounds lb = emitter.spot.bounds(ctx);
            lb.emitterId   = (int)emitterId;
            lights.push_back(lb);
        }
    }

    BVHLightSampler sampler;
    sampler.lightOffsets  = lightOffsets.data();
    sampler.environmentId = s.environmentId;
    sampler.build(lights.data(), (uint32_t)lights.size());
    scene.setLightBVH(sampler, (uint32_t)lights.size());

    delete[] sampler.nodes;
    delete[] sampler.bitTrails;
}

void LoadedScene::upload(Scene& scene) const {
    scene.clear();

    scene.setGeometry(meshBuffers(), (uint32_t)vertexPositions.size(), (uint32_t)faces.size());
    // Built before the textures and volumes, since the build needs extra memory for a moment
    scene.optix.build(scene.vertexPositions, scene.faces, meshes.data(), (uint32_t)meshes.size(),
                      instances.data(), (uint32_t)instances.size());

    scene.setMeshes(meshes.data(), (uint32_t)meshes.size());
    scene.setMaterials(materials.data(), (uint32_t)materials.size());
    scene.setInstances(instances.data(), (uint32_t)instances.size());
    scene.setMedia(media.data(), (uint32_t)media.size(), densities.data(), blackbody.data(), (uint32_t)blackbody.size());
    scene.setTextures(textures.data(), (uint32_t)textures.size(), texels.data());

    std::vector<Emitter> gpuEmitters = emitters;
    if (environmentId >= 0 && gpuEmitters[environmentId].type == EmitterType::Envmap)
        gpuEmitters[environmentId].envmap.sceneRadius = computeSceneRadius(*this);
    scene.setEmitters(gpuEmitters.data(), (uint32_t)gpuEmitters.size());

    scene.environmentId = environmentId;

    uploadEmitterDistribution(*this, gpuEmitters, scene);
    uploadEnvmapDistribution(*this, scene);

    // uploadBVH(*this, scene);
    uploadLightBVH(*this, scene);
}

} // namespace futaba
