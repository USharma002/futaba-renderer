#pragma once

#include <string>
#include <vector>
#include "obj_loader.h"
#include "scene_loader.h"

namespace futaba {

struct GLTFMaterial {
    Material material;
    bool     isEmissive = false;
    Emitter  emitter;              // area light, without an instance yet
};

// A mesh placed by a node of the file; the ids index GLTFScene
struct GLTFPart {
    int      meshId;
    int      materialId;
    Matrix4f toWorld;
};

struct GLTFScene {
    std::vector<OBJMesh>      meshes;
    std::vector<GLTFMaterial> materials;
    std::vector<GLTFPart>     parts;
};

// A .gltf or .glb file. Its textures and warnings are appended to out. Throws on failure.
GLTFScene loadGLTF(const std::string& path, LoadedScene& out);

} // namespace futaba
