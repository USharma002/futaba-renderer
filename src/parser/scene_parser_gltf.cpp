#include "scene_parser.h"
#include "xml_reader.h"
#include "gltf_loader.h"

// SceneParser: <shape type="gltf">, a .gltf or .glb file with its own materials

namespace futaba {

// The meshes of the file, with their materials. Loaded once per file.
const std::vector<SceneParser::GLTFShape>& SceneParser::gltfShapes(const pugi::xml_node& node) {
    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();
        if (tag == "bsdf" || tag == "emitter" || tag == "medium" || tag == "ref")
            warn("<" + tag + "> inside a gltf shape is not supported, ignored.");
    }

    const std::string file = (m_baseDir / parseProperties(node).getString("filename")).lexically_normal().string();
    if (const auto loaded = m_gltfShapes.find(file); loaded != m_gltfShapes.end())
        return loaded->second;

    GLTFScene scene;
    try {
        scene = loadGLTF(file, m_out);
    } catch (const std::exception& e) {
        throw std::runtime_error("Cannot load glTF '" + file + "': " + e.what());
    }

    const int firstMaterial = (int)m_out.materials.size();
    for (const GLTFMaterial& material : scene.materials)
        m_out.materials.push_back(material.material);

    std::vector<int> meshIds;
    for (const OBJMesh& mesh : scene.meshes)
        meshIds.push_back(addMesh(mesh));

    std::vector<GLTFShape>& shapes = m_gltfShapes[file];
    for (const GLTFPart& part : scene.parts) {
        const GLTFMaterial& material = scene.materials[part.materialId];

        GLTFShape gltf;
        gltf.shape.meshId     = meshIds[part.meshId];
        gltf.shape.materialId = firstMaterial + part.materialId;
        gltf.shape.emitterId  = -1;
        gltf.shape.toWorld    = part.toWorld;
        gltf.isEmissive       = material.isEmissive;
        gltf.emitter          = material.emitter;
        shapes.push_back(gltf);
    }
    return shapes;
}

void SceneParser::parseGLTF(const pugi::xml_node& node) {
    const Matrix4f toWorld = parseToWorld(node);
    for (const GLTFShape& gltf : gltfShapes(node)) {
        ShapeDef shape = gltf.shape;
        if (gltf.isEmissive) {
            shape.emitterId = (int)m_out.emitters.size();
            m_out.emitters.push_back(gltf.emitter);
        }
        addInstance(shape, toWorld);
    }
}

void SceneParser::addGLTFToGroup(const pugi::xml_node& node, std::vector<ShapeDef>& group) {
    const Matrix4f toGroup = parseToWorld(node);
    for (const GLTFShape& gltf : gltfShapes(node)) {
        if (gltf.isEmissive)
            warn("Emitters inside a shapegroup are not supported, ignored.");
        ShapeDef shape = gltf.shape;
        shape.toWorld = toGroup * shape.toWorld;
        group.push_back(shape);
    }
}

} // namespace futaba
