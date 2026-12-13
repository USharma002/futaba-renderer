#pragma once

#include <string>
#include <vector>
#include "types.cuh"
#include "scene.cuh"

namespace futaba {

// Radial distortion and chromatic aberration read from the sensor; all zero is an ideal lens
struct LensEffects {
    float   k1 = 0.f;
    float   k2 = 0.f;
    Color3f lateral = Color3f(0.f);
    Color3f axial   = Color3f(0.f);

    bool distorts() const { return k1 != 0.f || k2 != 0.f; }
    bool chromatic() const {
        return lateral.x != 0.f || lateral.y != 0.f || lateral.z != 0.f ||
               axial.x   != 0.f || axial.y   != 0.f || axial.z   != 0.f;
    }
};

struct LoadedScene {
    std::vector<Triangle>      triangles;   // object space, grouped by mesh
    std::vector<Mesh>          meshes;      // geometry only: triangleStart, triangleCount
    std::vector<MeshInstance>  instances;   // placed meshes; every shape is one
    std::vector<Material>      materials;   // indexed by MeshInstance::materialId
    std::vector<Emitter>       emitters;    // indexed by MeshInstance::emitterId
    std::vector<Medium>        media;       // indexed by MeshInstance::medium and cameraMedium
    std::vector<Texture>       textures;    // indexed by Material::*Tex and Emitter::textureId
    std::vector<uint32_t>      texels;      // bitmap pixels of all textures (see TexelFormat)
    
    int                        environmentId = -1;
    int                        cameraMedium  = -1;

    bool     hasCamera = false;
    Point3f  camOrigin;
    Point3f  camTarget;
    Vector3f camUp  = Vector3f(0.f, 1.f, 0.f);
    float    camFov = 45.f;          // vertical, in degrees
    float    camAperture      = 0.f;  // thin lens radius; 0 is a pinhole
    float    camFocusDistance = 1.f;
    LensEffects camLensEffects;
    
    int      filmWidth  = 768;
    int      filmHeight = 576;

    int         sampleCount = 0;   // <sampler> sample_count; 0 if not given
    int         maxDepth    = 0;   // <integrator> max_depth; -1 is unlimited, 0 if not given
    
    std::string integrator;        // <integrator> type, e.g. "path"; empty if not given

    std::vector<std::string> warnings;

    // Triangles in the world: each instance counts its mesh's triangles again.
    // triangles.size() is how many are stored.
    size_t renderedTriangleCount() const {
        size_t count = 0;
        for (const MeshInstance& inst : instances)
            count += meshes[inst.meshId].triangleCount;
        return count;
    }

    void upload(Scene& scene) const;
};

bool loadScene(const std::string& xmlPath, LoadedScene& out, std::string& error);

// Prints a summary of the loaded scene and its warnings to stdout.
void printSceneInfo(const LoadedScene& scene, const std::string& xmlPath, double loadMs);

} // namespace futaba
