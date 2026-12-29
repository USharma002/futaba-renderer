#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>
#include <pugixml.hpp>
#include "scene_loader.h"
#include "image_loader.h"
#include "obj_loader.h"
#include "proplist.h"

namespace futaba {

// Turns the elements of a Mitsuba or Nori scene file into LoadedScene arrays
class SceneParser {
public:
    SceneParser(const std::filesystem::path& baseDir, LoadedScene& out) : m_baseDir(baseDir), m_out(out) {}

    // Remembers elements with an id, so a <ref> can point to them from anywhere in the file
    void collectIds(const pugi::xml_node& root);

    void parseTopLevel(const pugi::xml_node& node);

    // Decodes every bitmap file the scene names on all cores, before parsing uses them
    void decodeImagesAhead(const pugi::xml_node& root);

private:
    using NodeMap = std::unordered_map<std::string, pugi::xml_node>;

    struct DecodedImage {
        Image image;
        Color3f mean;
        std::string error;
    };

    // A parsed <shape>: its mesh, what it is made of, and its own to_world
    struct ShapeDef {
        int meshId;
        int materialId;
        int emitterId;
        MediumInterface medium;
        Matrix4f toWorld;
    };

    // One mesh of a glTF file. Every placement of a glowing one gets its own copy of emitter.
    struct GLTFShape {
        ShapeDef shape;
        bool isEmissive;
        Emitter emitter;
    };

    std::filesystem::path m_baseDir;
    LoadedScene& m_out;

    NodeMap m_bsdfNodes;
    NodeMap m_textureNodes;
    NodeMap m_mediumNodes;
    NodeMap m_shapeGroupNodes;

    // Loaded once, reused by every reference
    std::unordered_map<std::string, Texture> m_images;                     // by filename and raw flag
    std::unordered_map<std::string, DecodedImage> m_decodedImages;         // by filename, until loadImage takes them
    std::unordered_map<std::string, Material> m_materials;                 // by id
    std::unordered_map<std::string, int> m_mediumIds;                      // by id
    std::unordered_map<std::string, int> m_meshIds;                        // by file and the options that change it
    std::unordered_map<std::string, std::vector<ShapeDef>> m_shapeGroups;  // by id
    std::unordered_map<std::string, std::vector<GLTFShape>> m_gltfShapes;  // by file

    void warn(const std::string& message) { m_out.warnings.push_back(message); }

    bool refersTo(const pugi::xml_node& node, const NodeMap& nodes) const;
    pugi::xml_node follow(const pugi::xml_node& node, const NodeMap& nodes, const std::string& what) const;
    bool isTexture(const pugi::xml_node& node) const;

    static DecodedImage decodeImage(const std::string& file);
    Texture loadImage(const std::filesystem::path& path, bool raw);
    int addTexture(const Texture& texture);
    int parseTexture(const pugi::xml_node& node, bool raw = false);

    Material parseBsdf(const pugi::xml_node& node, int depth = 0);
    void setBsdfTexture(Material& m, const std::string& bsdfType, const pugi::xml_node& node);
    bool setPrincipledTexture(Material& m, const std::string& name, const pugi::xml_node& node);
    void setFloatTexture(int& textureId, float& value, const pugi::xml_node& node);

    int parseEmitter(const pugi::xml_node& node);

    int parseMedium(const pugi::xml_node& node);
    DensityGrid parseGridVolume(const pugi::xml_node& volumeNode, const std::string& defaultGridName);
    BlackbodyEmission parseBlackbodyEmission(const pugi::xml_node& volumeNode, const PropertyList& mediumProps);
    void setShapeMedium(MediumInterface& medium, const pugi::xml_node& node);

    bool parseShape(const pugi::xml_node& node, bool inGroup, ShapeDef& shape);
    int shapeMesh(const std::string& type, const PropertyList& props);
    int addMesh(const OBJMesh& obj);
    void addInstance(const ShapeDef& shape, const Matrix4f& parentToWorld);
    const std::vector<ShapeDef>* parseShapeGroup(const std::string& id);
    void parseInstance(const pugi::xml_node& node);

    const std::vector<GLTFShape>& gltfShapes(const pugi::xml_node& node);
    void parseGLTF(const pugi::xml_node& node);
    void addGLTFToGroup(const pugi::xml_node& node, std::vector<ShapeDef>& group);

    void parseCamera(const pugi::xml_node& node);
    void parseSampler(const pugi::xml_node& node);
    void parseIntegrator(const pugi::xml_node& node);
};

} // namespace futaba
