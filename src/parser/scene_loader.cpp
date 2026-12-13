#include "scene_loader.h"
#include "obj_loader.h"
#include "ply_loader.h"
#include "image_loader.h"
#include "proplist.h"
#include "material_builders.h"
#include "shape_builders.h"
#include "emitter_builders.h"
#include "aabb.cuh"

#include <pugixml.hpp>
#include <algorithm>
#include <cstdio>
#include <map>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace fs = std::filesystem;

namespace futaba {

// ---------------------------------------------------------------------------
// Reading values from XML
// ---------------------------------------------------------------------------

static std::string attr(const pugi::xml_node& node, const char* name) {
    const pugi::xml_attribute a = node.attribute(name);
    if (!a)
        throw std::runtime_error(std::string("<") + node.name() + "> is missing attribute '" + name + "'");
    return a.value();
}

// True if only spaces follow position `used` in s
static bool onlySpacesAfter(const std::string& s, size_t used) {
    return s.find_first_not_of(" \t\r\n", used) == std::string::npos;
}

// The whole string must be a number: "1.5" is, "1.5abc" and "50mm" are not
static bool tryParseFloat(const std::string& s, float& value) {
    try {
        size_t used = 0;
        value = std::stof(s, &used);
        return onlySpacesAfter(s, used);
    } catch (const std::exception&) {
        return false;
    }
}

static float parseFloat(const std::string& s) {
    float value;
    if (!tryParseFloat(s, value))
        throw std::runtime_error("Expected a number, got '" + s + "'");
    return value;
}

static int parseInt(const std::string& s) {
    try {
        size_t used = 0;
        const int value = std::stoi(s, &used);
        if (onlySpacesAfter(s, used))
            return value;
    } catch (const std::exception&) {
    }
    throw std::runtime_error("Expected an integer, got '" + s + "'");
}

// "1 2 3" or "1, 2, 3"
static std::vector<float> parseFloats(const std::string& s) {
    std::string text = s;
    std::replace(text.begin(), text.end(), ',', ' ');
    std::istringstream stream(text);
    std::vector<float> values;
    float v;
    while (stream >> v) values.push_back(v);
    return values;
}

static Vector3f parseVec3(const std::string& s) {
    const std::vector<float> v = parseFloats(s);
    if (v.size() != 3)
        throw std::runtime_error("Expected 3 values, got '" + s + "'");
    return Vector3f(v[0], v[1], v[2]);
}

// One value is a grey
static Vector3f parseColor(const std::string& s) {
    const std::vector<float> v = parseFloats(s);
    if (v.size() == 1) return Vector3f(v[0], v[0], v[0]);
    if (v.size() == 3) return Vector3f(v[0], v[1], v[2]);
    throw std::runtime_error("Expected 1 or 3 values, got '" + s + "'");
}

static Point3f parsePoint(const std::string& s) {
    const Vector3f v = parseVec3(s);
    return Point3f(v.x, v.y, v.z);
}

// value="x, y, z" (one value fills all three), or separate x, y, z attributes
static Vector3f parseXYZ(const pugi::xml_node& node, float defaultValue) {
    if (node.attribute("value"))
        return parseColor(attr(node, "value"));
    return Vector3f(node.attribute("x").as_float(defaultValue),
                    node.attribute("y").as_float(defaultValue),
                    node.attribute("z").as_float(defaultValue));
}

static bool isPropertyTag(const std::string& tag) {
    return tag == "boolean" || tag == "integer" || tag == "float"  || tag == "string" || tag == "point" ||
           tag == "vector"  || tag == "color"   || tag == "rgb"    || tag == "spectrum";
}

// The <float>, <color>, <string>, ... children of node
static PropertyList parseProperties(const pugi::xml_node& node) {
    PropertyList props;

    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();
        if (!isPropertyTag(tag)) continue;
        const std::string name = attr(child, "name");

        if (tag == "point") {
            const Vector3f v = parseXYZ(child, 0.f);
            props.setPoint(name, Point3f(v.x, v.y, v.z));
        }
        else if (tag == "vector") {
            props.setVector(name, parseXYZ(child, 0.f));
        }
        else if (tag == "boolean") {
            const std::string value = attr(child, "value");
            props.setBoolean(name, value == "true" || value == "1");
        }
        else if (tag == "integer") {
            props.setInteger(name, parseInt(attr(child, "value")));
        }
        else if (tag == "float") {
            // Values that are not plain numbers, like "50mm", are kept as strings
            const std::string value = attr(child, "value");
            float number;
            if (tryParseFloat(value, number))
                props.setFloat(name, number);
            else
                props.setString(name, value);
        }
        else if (tag == "string") {
            props.setString(name, attr(child, "value"));
        }
        else {
            props.setColor(name, parseColor(attr(child, "value")));
        }
    }
    return props;
}

// <transform> with translate, scale, rotate, matrix and lookat, applied in order
static Matrix4f parseTransform(const pugi::xml_node& node) {
    Matrix4f transform;

    for (const pugi::xml_node& op : node.children()) {
        const std::string tag = op.name();
        Matrix4f step;

        if (tag == "translate") {
            step = Matrix4f::translate(parseXYZ(op, 0.f));
        }
        else if (tag == "scale") {
            step = Matrix4f::scale(parseXYZ(op, 1.f));
        }
        else if (tag == "rotate") {
            Vector3f axis(op.attribute("x").as_float(0.f),
                          op.attribute("y").as_float(0.f),
                          op.attribute("z").as_float(0.f));
            if (op.attribute("axis"))
                axis = parseVec3(attr(op, "axis"));

            step = Matrix4f::rotate(axis, parseFloat(attr(op, "angle")));
        }
        else if (tag == "matrix") {
            const std::vector<float> values = parseFloats(attr(op, "value"));
            if (values.size() != 16)
                throw std::runtime_error("<matrix> expects 16 values");

            for (int row = 0; row < 4; ++row)
                for (int column = 0; column < 4; ++column)
                    step.m[row][column] = values[row * 4 + column];
        }
        else if (tag == "lookat") {
            Vector3f up(0.f, 1.f, 0.f);
            if (op.attribute("up"))
                up = parseVec3(attr(op, "up"));

            step = Matrix4f::lookAt(parsePoint(attr(op, "origin")), parsePoint(attr(op, "target")), up);
        }
        else {
            throw std::runtime_error("Unknown transform op <" + tag + ">");
        }

        // Later operations apply after earlier ones
        transform = step * transform;
    }
    return transform;
}

// Mitsuba's <default name="x" value="..."/>: replaces $x in every attribute
static void substituteDefaults(pugi::xml_node node, const std::vector<std::pair<std::string, std::string>>& defaults) {
    for (pugi::xml_attribute attribute : node.attributes()) {
        std::string value = attribute.value();
        if (value.find('$') == std::string::npos)
            continue;

        for (const auto& [key, replacement] : defaults) {
            size_t position = value.find(key);
            while (position != std::string::npos) {
                value.replace(position, key.size(), replacement);
                position = value.find(key, position + replacement.size());
            }
        }
        attribute.set_value(value.c_str());
    }
    for (pugi::xml_node child : node.children())
        substituteDefaults(child, defaults);
}

static void substituteDefaults(pugi::xml_node root) {
    std::vector<std::pair<std::string, std::string>> defaults;
    for (const pugi::xml_node& d : root.children("default"))
        defaults.emplace_back("$" + std::string(d.attribute("name").value()), d.attribute("value").value());

    // Longest first, so $scale is not replaced inside $scale_x
    std::sort(defaults.begin(), defaults.end(),
              [](const auto& a, const auto& b) { return a.first.size() > b.first.size(); });
    if (!defaults.empty())
        substituteDefaults(root, defaults);
}

// Line of a character offset in the file's text, counted from 1
static int lineNumber(const std::string& text, ptrdiff_t offset) {
    const ptrdiff_t end = std::min<ptrdiff_t>(offset, (ptrdiff_t)text.size());
    return 1 + (int)std::count(text.begin(), text.begin() + end, '\n');
}

static Color3f getSpectrum(const PropertyList& props, const std::string& name, const Color3f& def) {
    if (props.isFloat(name)) return Color3f(props.getFloat(name));
    return props.getColor(name, def);
}

// ---------------------------------------------------------------------------
// SceneParser: turns the scene's XML elements into LoadedScene arrays
// ---------------------------------------------------------------------------

class SceneParser {
public:
    SceneParser(const fs::path& baseDir, LoadedScene& out) : m_baseDir(baseDir), m_out(out) {}

    void collectIds(const pugi::xml_node& root);
    void parseTopLevel(const pugi::xml_node& node);

private:
    using NodeMap = std::unordered_map<std::string, pugi::xml_node>;

    struct Image {
        uint32_t    offset;   // into LoadedScene::texels
        int         width, height;
        TexelFormat format;
        Color3f     mean;
    };

    // A parsed <shape>: its mesh, what it is made of, and its own to_world
    struct ShapeDef {
        int             meshId;
        int             materialId;
        int             emitterId;
        MediumInterface medium;
        Matrix4f        toWorld;
    };

    fs::path     m_baseDir;
    LoadedScene& m_out;

    // Elements with an id, so a <ref> can point to them from anywhere in the file
    NodeMap m_bsdfNodes;
    NodeMap m_textureNodes;
    NodeMap m_mediumNodes;
    NodeMap m_shapeGroupNodes;

    // Loaded once, reused by every reference
    std::unordered_map<std::string, Image>                 m_images;       // by filename and raw flag
    std::unordered_map<std::string, int>                   m_mediumIds;    // by id
    std::unordered_map<std::string, int>                   m_meshIds;      // by file and the options that change it
    std::unordered_map<std::string, std::vector<ShapeDef>> m_shapeGroups;  // by id

    void warn(const std::string& message) { m_out.warnings.push_back(message); }

    // References
    bool           refersTo(const pugi::xml_node& node, const NodeMap& nodes) const;
    pugi::xml_node follow(const pugi::xml_node& node, const NodeMap& nodes, const std::string& what) const;
    bool           isTexture(const pugi::xml_node& node) const;

    // Textures
    Image loadImage(const fs::path& file, bool raw);
    int   parseTexture(const pugi::xml_node& node, bool raw = false);

    // BSDFs
    Material parseBsdf(const pugi::xml_node& node, int depth = 0);
    void     setBsdfTexture(Material& m, const std::string& bsdfType, const pugi::xml_node& node);

    // Emitters and media
    int  parseEmitter(const pugi::xml_node& node);
    int  parseMedium(const pugi::xml_node& node);
    void setShapeMedium(MediumInterface& medium, const pugi::xml_node& node);

    // Shapes and instances
    bool    parseShape(const pugi::xml_node& node, bool inGroup, ShapeDef& shape);
    int     shapeMesh(const std::string& type, const PropertyList& props);
    OBJMesh loadShapeMesh(const std::string& type, const PropertyList& props);
    int     addMesh(const OBJMesh& obj);
    void    addInstance(const ShapeDef& shape, const Matrix4f& parentToWorld);
    const std::vector<ShapeDef>* parseShapeGroup(const std::string& id);
    void    parseInstance(const pugi::xml_node& node);

    // Camera and render settings
    void parseCamera(const pugi::xml_node& node);
    void parseSampler(const pugi::xml_node& node);
    void parseIntegrator(const pugi::xml_node& node);
};

void SceneParser::collectIds(const pugi::xml_node& root) {
    for (const pugi::xml_node& node : root.children()) {
        const std::string id   = node.attribute("id").value();
        const std::string tag  = node.name();
        const std::string type = node.attribute("type").value();
        if (id.empty()) continue;

        if      (tag == "bsdf")                          m_bsdfNodes[id]       = node;
        else if (tag == "texture")                       m_textureNodes[id]    = node;
        else if (tag == "medium")                        m_mediumNodes[id]     = node;
        else if (tag == "shape" && type == "shapegroup") m_shapeGroupNodes[id] = node;
    }
}

// Top-level <bsdf> and <texture> elements are only loaded when something refers to them
void SceneParser::parseTopLevel(const pugi::xml_node& node) {
    const std::string tag  = node.name();
    const std::string type = node.attribute("type").value();

    if (tag == "shape" && type == "shapegroup") {
        return;
    }
    else if (tag == "shape" && type == "instance") {
        parseInstance(node);
    }
    else if (tag == "shape" || tag == "mesh") {
        ShapeDef shape;
        if (parseShape(node, false, shape))
            addInstance(shape, Matrix4f());
    }
    else if (tag == "camera" || tag == "sensor") {
        parseCamera(node);
    }
    else if (tag == "sampler") {
        parseSampler(node);
    }
    else if (tag == "integrator") {
        parseIntegrator(node);
    }
    else if (tag == "emitter" && type == "area") {
        warn("An area emitter must be inside a shape, ignored.");
    }
    else if (tag == "emitter") {
        parseEmitter(node);
    }
    else if (tag == "medium") {
        parseMedium(node);
    }
}

// ---------------------------------------------------------------------------
// References
// ---------------------------------------------------------------------------

// <ref id="..."/> to one of nodes
bool SceneParser::refersTo(const pugi::xml_node& node, const NodeMap& nodes) const {
    return std::string(node.name()) == "ref" && nodes.count(node.attribute("id").value()) != 0;
}

// The element a <ref> points to, or node itself if it is not a <ref>
pugi::xml_node SceneParser::follow(const pugi::xml_node& node, const NodeMap& nodes, const std::string& what) const {
    if (std::string(node.name()) != "ref")
        return node;
    const std::string id = attr(node, "id");
    const auto it = nodes.find(id);
    if (it == nodes.end())
        throw std::runtime_error("Unknown " + what + " reference '" + id + "'");
    return it->second;
}

bool SceneParser::isTexture(const pugi::xml_node& node) const {
    return std::string(node.name()) == "texture" || refersTo(node, m_textureNodes);
}

// ---------------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------------

// Appends the image's pixels to LoadedScene::texels, once per file
SceneParser::Image SceneParser::loadImage(const fs::path& file, bool raw) {
    const std::string key = file.string() + (raw ? "|raw" : "");
    if (const auto it = m_images.find(key); it != m_images.end())
        return it->second;

    int width = 0, height = 0;
    TexelFormat format;
    std::vector<uint32_t> pixels;
    futaba::loadImage(file.string(), raw, width, height, pixels, format);

    double sum[3] = { 0, 0, 0 };
    for (uint32_t word : pixels) {
        const Color3f p = decodeTexel(word, format);
        sum[0] += p.x;
        sum[1] += p.y;
        sum[2] += p.z;
    }
    const double n = (double)std::max<size_t>(pixels.size(), 1);

    Image img;
    img.offset = (uint32_t)m_out.texels.size();
    img.width  = width;
    img.height = height;
    img.format = format;
    img.mean   = Color3f((float)(sum[0] / n), (float)(sum[1] / n), (float)(sum[2] / n));

    m_out.texels.insert(m_out.texels.end(), pixels.begin(), pixels.end());
    m_images[key] = img;
    return img;
}

// <texture type="bitmap|checkerboard"> or <ref id="..."/>. Returns the texture id, or -1.
// raw skips sRGB decoding (normal and bump maps).
int SceneParser::parseTexture(const pugi::xml_node& ref, bool raw) {
    const pugi::xml_node node = follow(ref, m_textureNodes, "texture");
    const std::string type = node.attribute("type") ? node.attribute("type").value() : "bitmap";
    const PropertyList props = parseProperties(node);

    Texture tex;
    if (type == "bitmap") {
        const Image img = loadImage(m_baseDir / props.getString("filename"), raw || props.getBoolean("raw", false));
        tex.type     = TextureType::Bitmap;
        tex.format   = img.format;
        tex.offset   = img.offset;
        tex.width    = img.width;
        tex.height   = img.height;
        tex.mean     = img.mean;
        tex.bilinear = props.getString("filter_type", "bilinear") != "nearest";

        const std::string wrap = props.getString("wrap_mode", "repeat");
        if      (wrap == "mirror") tex.wrap = WrapMode::Mirror;
        else if (wrap == "clamp")  tex.wrap = WrapMode::Clamp;
        else                       tex.wrap = WrapMode::Repeat;
    }
    else if (type == "checkerboard") {
        tex.type   = TextureType::Checkerboard;
        tex.color0 = props.getColor("color0", Color3f(0.4f));
        tex.color1 = props.getColor("color1", Color3f(0.2f));
        tex.mean   = (tex.color0 + tex.color1) * 0.5f;
    }
    else {
        warn("Texture type '" + type + "' is not supported, ignored.");
        return -1;
    }

    for (const pugi::xml_node& child : node.children("transform")) {
        if (std::string(child.attribute("name").value()) != "to_uv") continue;
        const Matrix4f M = parseTransform(child);
        tex.uvScale  = Point2f(M.m[0][0], M.m[1][1]);
        tex.uvOffset = Point2f(M.m[0][3], M.m[1][3]);
    }

    m_out.textures.push_back(tex);
    return (int)m_out.textures.size() - 1;
}

// ---------------------------------------------------------------------------
// BSDFs
// ---------------------------------------------------------------------------

// <bsdf type="..."> or <ref id="..."/>. The wrappers twosided, mask, bumpmap and normalmap
// load the BSDF inside them and add their flag or texture to it.
Material SceneParser::parseBsdf(const pugi::xml_node& ref, int depth) {
    if (depth > 8)
        throw std::runtime_error("BSDF references nest too deeply");

    const pugi::xml_node node = follow(ref, m_bsdfNodes, "BSDF");
    const std::string type = attr(node, "type");
    const bool wrapper = type == "twosided" || type == "mask" || type == "bumpmap" || type == "normalmap";

    if (!wrapper) {
        Material m = makeMaterial(type, parseProperties(node), m_out.warnings);
        for (const pugi::xml_node& child : node.children())
            if (isTexture(child))
                setBsdfTexture(m, type, child);
        return m;
    }

    pugi::xml_node inner;
    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();
        if ((tag == "bsdf" || tag == "ref") && !isTexture(child)) {
            inner = child;
            break;
        }
    }
    if (!inner)
        throw std::runtime_error("<bsdf type=\"" + type + "\"> has no nested BSDF");

    Material m = parseBsdf(inner, depth + 1);

    if (type == "twosided")
        m.twoSided = true;
    if (type == "mask")
        warn("Opacity masks are not supported yet; masked BSDFs are opaque.");
    if (type == "bumpmap")
        m.bumpScale = parseProperties(node).getFloat("scale", 1.f);

    for (const pugi::xml_node& child : node.children()) {
        if (!isTexture(child)) continue;
        if (type == "normalmap") m.normalTex = parseTexture(child, true);
        if (type == "bumpmap")   m.bumpTex   = parseTexture(child, true);
    }
    return m;
}

// A <texture name="..."> inside a BSDF replaces the parameter of that name
void SceneParser::setBsdfTexture(Material& m, const std::string& bsdfType, const pugi::xml_node& node) {
    const std::string name = node.attribute("name").value();

    if (name == "albedo" || name == "reflectance" || name == "diffuse_reflectance" ||
        name == "diffuseReflectance" || name == "kd") {
        m.albedoTex = parseTexture(node);
        if (m.albedoTex >= 0) m.albedo = m_out.textures[m.albedoTex].mean;
    }
    else if (name == "specular_reflectance" || name == "specularReflectance") {
        m.specularTex = parseTexture(node);
        if (m.specularTex >= 0) m.specularReflectance = m_out.textures[m.specularTex].mean;
    }
    else if (name == "normalmap") {
        m.normalTex = parseTexture(node, true);
    }
    else {
        warn("Texture '" + name + "' on BSDF '" + bsdfType + "' is not supported, ignored.");
    }
}

// ---------------------------------------------------------------------------
// Emitters and media
// ---------------------------------------------------------------------------

// <emitter type="..."> inside a shape (area) or at the top level (point, spot, directional,
// constant, envmap). Returns its index in LoadedScene::emitters, or -1.
int SceneParser::parseEmitter(const pugi::xml_node& node) {
    const std::string type = attr(node, "type");
    const PropertyList props = parseProperties(node);

    Matrix4f toWorld;
    for (const pugi::xml_node& child : node.children("transform"))
        toWorld = parseTransform(child);

    Emitter e;
    if (!makeEmitter(type, props, toWorld, e, m_out.warnings))
        return -1;

    if (e.type == EmitterType::Envmap) {
        if (m_out.environmentId >= 0) {
            warn("More than one environment emitter; only the first is used.");
            return -1;
        }

        Texture tex;
        if (type == "constant") {
            tex.format = TexelFormat::Linear8;
            tex.offset = (uint32_t)m_out.texels.size();
            tex.width  = 1;
            tex.height = 1;
            tex.mean   = Color3f(1.f);
            m_out.texels.push_back(0x00FFFFFFu);
        } else {
            const Image img = loadImage(m_baseDir / props.getString("filename"), false);
            tex.format = img.format;
            tex.offset = img.offset;
            tex.width  = img.width;
            tex.height = img.height;
            tex.mean   = img.mean;
        }
        m_out.textures.push_back(tex);
        e.envmap.textureId = (int)m_out.textures.size() - 1;
    }

    for (const pugi::xml_node& child : node.children()) {
        if (!isTexture(child)) continue;
        const std::string name = child.attribute("name").value();
        if (e.type == EmitterType::Area && name == "radiance") {
            e.area.textureId = parseTexture(child);
            if (e.area.textureId >= 0) e.area.radiance = m_out.textures[e.area.textureId].mean;
        } else {
            warn("Texture '" + name + "' on an emitter is not supported, ignored.");
        }
    }

    m_out.emitters.push_back(e);
    const int id = (int)m_out.emitters.size() - 1;
    if (e.type == EmitterType::Envmap)
        m_out.environmentId = id;
    return id;
}

// <medium type="homogeneous"> or <ref id="..."/>
int SceneParser::parseMedium(const pugi::xml_node& ref) {
    const pugi::xml_node node = follow(ref, m_mediumNodes, "medium");
    const std::string id = node.attribute("id").value();

    if (!id.empty() && m_mediumIds.count(id))
        return m_mediumIds[id];

    const std::string type = attr(node, "type");
    if (type != "homogeneous")
        throw std::runtime_error("Medium type '" + type + "' is not supported yet");

    const PropertyList props = parseProperties(node);
    const float   scale   = props.getFloat("scale", 1.f);
    const Color3f albedo  = getSpectrum(props, "albedo", Color3f(0.75f));
    const Color3f sigma_t = getSpectrum(props, "sigma_t", Color3f(1.f)) * scale;

    Medium medium;
    medium.sigma_s = albedo * sigma_t;
    medium.sigma_a = (Color3f(1.f) - albedo) * sigma_t;

    if (const pugi::xml_node phase = node.child("phase")) {
        const std::string phaseType = attr(phase, "type");
        if (phaseType == "hg") {
            medium.phase.type = PHASE_ID_HG;
            medium.phase.g    = getSpectrum(parseProperties(phase), "g", Color3f(0.8f));
        }
        else if (phaseType != "isotropic") {
            warn("Phase function '" + phaseType + "' is not supported, isotropic used.");
        }
    }

    m_out.media.push_back(medium);
    const int mediumId = (int)m_out.media.size() - 1;
    if (!id.empty())
        m_mediumIds[id] = mediumId;
    return mediumId;
}

void SceneParser::setShapeMedium(MediumInterface& medium, const pugi::xml_node& node) {
    const std::string side = attr(node, "name");
    if      (side == "interior") medium.inside  = parseMedium(node);
    else if (side == "exterior") medium.outside = parseMedium(node);
    else warn("A medium on a shape needs name=\"interior\" or \"exterior\", ignored.");
}

// ---------------------------------------------------------------------------
// Shapes and instances
// ---------------------------------------------------------------------------

// <mesh type="obj"> (Nori) or <shape type="obj|ply|rectangle|cube|sphere|disk|cylinder"> (Mitsuba)
//     <string name="filename" value="..."/>
//     <transform name="to_world"> ... </transform>
//     <bsdf type="..."> ... </bsdf>  or  <ref id="..."/>
//     <emitter type="area"> ... </emitter>
//     <medium name="interior|exterior"> ... </medium>  or  <ref name="interior|exterior" id="..."/>
// </mesh>
// Returns false if the shape type is not supported.
bool SceneParser::parseShape(const pugi::xml_node& node, bool inGroup, ShapeDef& shape) {
    const std::string type = attr(node, "type");
    if (type != "obj" && type != "ply" && !isBuiltinShape(type)) {
        warn("Shape type '" + type + "' is not supported" + (inGroup ? " in a shapegroup" : " yet") + ", skipped.");
        return false;
    }

    Matrix4f        toWorld;
    Material        material  = makeMaterial("diffuse", PropertyList(), m_out.warnings);
    bool            hasBsdf   = false;
    int             emitterId = -1;
    MediumInterface medium;

    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();

        if (tag == "transform") {
            toWorld = parseTransform(child);
        }
        else if (tag == "bsdf" || refersTo(child, m_bsdfNodes)) {
            material = parseBsdf(child);
            hasBsdf  = true;
        }
        else if (tag == "medium" || refersTo(child, m_mediumNodes)) {
            setShapeMedium(medium, child);
        }
        else if (tag == "emitter") {
            const std::string emitterType = attr(child, "type");
            if (emitterType != "area")
                warn("Emitter '" + emitterType + "' inside a shape is not supported, ignored.");
            else if (inGroup)
                warn("Emitters inside a shapegroup are not supported, ignored.");
            else
                emitterId = parseEmitter(child);
        }
        else if (tag == "ref") {
            warn("Reference '" + attr(child, "id") + "' is not a BSDF or a medium, ignored.");
        }
    }

    // Mitsuba gives a light without a BSDF a black surface, Nori a 0.5 diffuse one
    if (!hasBsdf && emitterId >= 0 && std::string(node.name()) == "shape")
        material.albedo = Color3f(0.f);

    m_out.materials.push_back(material);

    shape.meshId     = shapeMesh(type, parseProperties(node));
    shape.materialId = (int)m_out.materials.size() - 1;
    shape.emitterId  = emitterId;
    shape.medium     = medium;
    shape.toWorld    = toWorld;
    return true;
}

// The mesh id for a shape. A file loaded before with the same options is reused, so
// shapes that differ only in material or to_world share their triangles.
int SceneParser::shapeMesh(const std::string& type, const PropertyList& props) {
    if (isBuiltinShape(type))
        return addMesh(loadShapeMesh(type, props));

    const std::string key = type + "|" + (m_baseDir / props.getString("filename")).lexically_normal().string() +
                            "|" + (props.getBoolean("flip_normals", false) ? "flip" : "") +
                            "|" + (props.getBoolean("face_normals", props.getBoolean("faceNormals", false)) ? "face" : "");
    auto it = m_meshIds.find(key);
    if (it != m_meshIds.end())
        return it->second;

    const int id = addMesh(loadShapeMesh(type, props));
    m_meshIds[key] = id;
    return id;
}

OBJMesh SceneParser::loadShapeMesh(const std::string& type, const PropertyList& props) {
    OBJMesh mesh;
    if (isBuiltinShape(type))
        mesh = makeBuiltinShape(type, props);
    else if (type == "obj")
        mesh = loadOBJ((m_baseDir / props.getString("filename")).string());
    else
        mesh = loadPLY((m_baseDir / props.getString("filename")).string());

    if (props.getBoolean("flip_normals", false))
        flipNormals(mesh);
    if (props.getBoolean("face_normals", props.getBoolean("faceNormals", false)))
        std::fill(mesh.normalIndex.begin(), mesh.normalIndex.end(), -1);
    return mesh;
}

// Object-space triangles, shared by every instance of the mesh. Returns the mesh's index.
int SceneParser::addMesh(const OBJMesh& obj) {
    Mesh mesh;
    mesh.triangleStart = (uint32_t)m_out.triangles.size();
    mesh.triangleCount = (uint32_t)obj.triangleCount();

    for (size_t i = 0; i < obj.triangleCount(); ++i) {
        const int* v = &obj.vertexIndex[3 * i];
        const int* n = &obj.normalIndex[3 * i];
        const int* t = obj.texcoordIndex.empty() ? nullptr : &obj.texcoordIndex[3 * i];

        Triangle tri;
        tri.p0 = obj.positions[v[0]];
        tri.p1 = obj.positions[v[1]];
        tri.p2 = obj.positions[v[2]];

        tri.has_normals = n[0] >= 0 && n[1] >= 0 && n[2] >= 0;
        if (tri.has_normals) {
            tri.n0 = obj.normals[n[0]];
            tri.n1 = obj.normals[n[1]];
            tri.n2 = obj.normals[n[2]];
        }

        tri.has_uvs = t && t[0] >= 0 && t[1] >= 0 && t[2] >= 0;
        if (tri.has_uvs) {
            tri.uv0 = obj.texcoords[t[0]];
            tri.uv1 = obj.texcoords[t[1]];
            tri.uv2 = obj.texcoords[t[2]];
        }
        m_out.triangles.push_back(tri);
    }

    m_out.meshes.push_back(mesh);
    return (int)m_out.meshes.size() - 1;
}

// Places a shape in the world. parentToWorld is the instance's transform, or identity.
void SceneParser::addInstance(const ShapeDef& shape, const Matrix4f& parentToWorld) {
    MeshInstance inst;

    inst.meshId     = (uint32_t)shape.meshId;
    inst.materialId = shape.materialId;
    inst.emitterId  = shape.emitterId;
    inst.medium     = shape.medium;

    // A shape inside a shapegroup has its own to_world, applied before the instance's
    inst.toWorld = parentToWorld * shape.toWorld;

    if (std::abs(inst.toWorld.determinant()) < 1e-12f)
        throw std::runtime_error("Transform is not invertible");

    inst.toObject = inst.toWorld.inverse();

    // The light on this shape samples this instance, which is about to get index size()
    if (inst.emitterId >= 0 && m_out.emitters[inst.emitterId].type == EmitterType::Area)
        m_out.emitters[inst.emitterId].area.instanceId = (uint32_t)m_out.instances.size();

    m_out.instances.push_back(inst);
}

// The shapes of <shape type="shapegroup" id="...">, loaded the first time an instance uses it.
// Returns nullptr if there is no group with this id.
const std::vector<SceneParser::ShapeDef>* SceneParser::parseShapeGroup(const std::string& id) {
    if (const auto loaded = m_shapeGroups.find(id); loaded != m_shapeGroups.end())
        return &loaded->second;

    const auto groupNode = m_shapeGroupNodes.find(id);
    if (groupNode == m_shapeGroupNodes.end())
        return nullptr;

    std::vector<ShapeDef>& shapes = m_shapeGroups[id];
    for (const pugi::xml_node& child : groupNode->second.children()) {
        const std::string tag  = child.name();
        const std::string type = child.attribute("type").value();
        if (tag != "shape" && tag != "mesh") continue;

        if (type == "shapegroup" || type == "instance") {
            warn("Nested shapegroups and instances are not supported, skipped.");
            continue;
        }
        ShapeDef shape;
        if (parseShape(child, true, shape))
            shapes.push_back(shape);
    }
    return &shapes;
}

// <shape type="instance"> <ref id="group"/> <transform name="to_world"> ... </transform> </shape>
void SceneParser::parseInstance(const pugi::xml_node& node) {
    Matrix4f    toWorld;
    std::string groupId;

    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();
        if      (tag == "transform") toWorld = parseTransform(child);
        else if (tag == "ref")       groupId = attr(child, "id");
    }

    const std::vector<ShapeDef>* shapes = parseShapeGroup(groupId);
    if (!shapes) {
        warn("Instance of unknown shapegroup '" + groupId + "', skipped.");
        return;
    }
    for (const ShapeDef& shape : *shapes)
        addInstance(shape, toWorld);
}

// ---------------------------------------------------------------------------
// Camera and render settings
// ---------------------------------------------------------------------------

// The camera's fov in degrees, converted to vertical. Nori and Mitsuba measure it along x by default;
// a focal_length is for a 35 mm film and measured along the diagonal.
static float computeVerticalFov(const PropertyList& props, float aspect, bool nori) {
    float fov;
    std::string axis;

    if (props.has("focal_length")) {
        // "50mm", or a plain number of millimetres
        float focalLength;
        if (props.isFloat("focal_length")) {
            focalLength = props.getFloat("focal_length");
        }
        else {
            std::string text = props.getString("focal_length");
            if (text.size() > 2 && text.compare(text.size() - 2, 2, "mm") == 0)
                text.resize(text.size() - 2);
            focalLength = parseFloat(text);
        }

        const float diagonal35mm = std::sqrt(36.f * 36.f + 24.f * 24.f);
        fov  = radToDeg(2.f * std::atan(diagonal35mm / (2.f * focalLength)));
        axis = "diagonal";
    }
    else {
        fov  = props.getFloat("fov", nori ? 30.f : 45.f);
        axis = props.getString("fov_axis", "x");
    }

    if (axis == "smaller") axis = aspect > 1.f ? "y" : "x";
    if (axis == "larger")  axis = aspect > 1.f ? "x" : "y";

    float tanHalfY = std::tan(degToRad(fov) * 0.5f);
    if      (axis == "x")        tanHalfY /= aspect;
    else if (axis == "diagonal") tanHalfY /= std::sqrt(aspect * aspect + 1.f);
    else if (axis != "y")
        throw std::runtime_error("Unknown fov_axis '" + axis + "'");

    return radToDeg(2.f * std::atan(tanHalfY));
}

// <camera type="perspective"> (Nori) or <sensor type="perspective|thinlens"> (Mitsuba)
//     <float name="fov" value="..."/>  or  <string name="focal_length" value="50mm"/>
//     <string name="fov_axis" value="x|y|diagonal|smaller|larger"/>
//     <transform name="to_world"> ... </transform>
//     <film> <integer name="width"/> <integer name="height"/> </film>
//     <medium> ... </medium>  or  <ref id="..."/>   (the medium the camera is in)
// </camera>
void SceneParser::parseCamera(const pugi::xml_node& node) {
    const PropertyList props = parseProperties(node);
    const bool nori = std::string(node.name()) == "camera";

    Matrix4f     toWorld;
    PropertyList film;
    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();
        if      (tag == "transform") toWorld = parseTransform(child);
        else if (tag == "film")      film = parseProperties(child);
        else if (tag == "sampler")   parseSampler(child);
        else if (tag == "medium" || refersTo(child, m_mediumNodes)) m_out.cameraMedium = parseMedium(child);
    }

    m_out.filmWidth  = props.getInteger("width",  film.getInteger("width",  nori ? 1280 : 768));
    m_out.filmHeight = props.getInteger("height", film.getInteger("height", nori ? 720  : 576));
    m_out.camFov     = computeVerticalFov(props, (float)m_out.filmWidth / (float)m_out.filmHeight, nori);

    if (attr(node, "type") == "thinlens") {
        m_out.camAperture      = props.getFloat("aperture_radius", 0.f);
        m_out.camFocusDistance = props.getFloat("focus_distance", 1.f);
    }

    m_out.camLensEffects.k1      = props.getFloat("distortion_k1", 0.f);
    m_out.camLensEffects.k2      = props.getFloat("distortion_k2", 0.f);
    m_out.camLensEffects.lateral = props.getColor("chromatic_lateral", Color3f(0.f));
    m_out.camLensEffects.axial   = props.getColor("chromatic_axial", Color3f(0.f));

    // The camera looks down +z in its own space
    m_out.camOrigin = toWorld * Point3f(0.f, 0.f, 0.f);
    m_out.camTarget = toWorld * Point3f(0.f, 0.f, 1.f);
    m_out.camUp     = normalize(toWorld * Vector3f(0.f, 1.f, 0.f));
    m_out.hasCamera = true;
}

// <sampler> <integer name="sample_count"/> </sampler>, top level (Nori) or in the sensor (Mitsuba)
void SceneParser::parseSampler(const pugi::xml_node& node) {
    m_out.sampleCount = parseProperties(node).getInteger("sample_count", m_out.sampleCount);
}

// <integrator type="path"> <integer name="max_depth"/> </integrator>
void SceneParser::parseIntegrator(const pugi::xml_node& node) {
    m_out.integrator = attr(node, "type");
    m_out.maxDepth   = parseProperties(node).getInteger("max_depth", m_out.maxDepth);
}

// ---------------------------------------------------------------------------
// Loading
// ---------------------------------------------------------------------------

static void removeDuplicates(std::vector<std::string>& messages) {
    std::vector<std::string> unique;
    for (const std::string& m : messages)
        if (std::find(unique.begin(), unique.end(), m) == unique.end())
            unique.push_back(m);
    messages = unique;
}

bool loadScene(const std::string& xmlPath, LoadedScene& out, std::string& error) {
    out = LoadedScene();

    // The text is kept to turn error offsets into line numbers
    std::ifstream file(xmlPath, std::ios::binary);
    if (!file) {
        error = "Cannot open " + xmlPath;
        return false;
    }
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    pugi::xml_document doc;
    const pugi::xml_parse_result result = doc.load_buffer(text.data(), text.size());
    if (!result) {
        error = "XML parse error at line " + std::to_string(lineNumber(text, result.offset)) + ": " +
                result.description();
        return false;
    }

    const pugi::xml_node root = doc.child("scene");
    if (!root) {
        error = "Root element is not <scene>";
        return false;
    }
    substituteDefaults(root);

    SceneParser parser(fs::path(xmlPath).parent_path(), out);
    parser.collectIds(root);

    for (const pugi::xml_node& node : root.children()) {
        try {
            parser.parseTopLevel(node);
        } catch (const std::exception& e) {
            error = "<" + std::string(node.name()) + "> at line " +
                    std::to_string(lineNumber(text, node.offset_debug())) + ": " + e.what();
            return false;
        }
    }

    removeDuplicates(out.warnings);

    if (out.instances.empty()) {
        error = "Scene contains no geometry.";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Scene summary
// ---------------------------------------------------------------------------

// "diffuse 3, mirror 1"
static std::string countList(const std::map<std::string, int>& counts) {
    std::string text;
    for (const auto& [name, n] : counts) {
        if (!text.empty()) text += ", ";
        text += name + " " + std::to_string(n);
    }
    return text;
}

void printSceneInfo(const LoadedScene& s, const std::string& xmlPath, double loadMs) {
    static const char* bsdfNames[] = { "diffuse", "dielectric", "mirror", "conductor", "roughconductor",
                                       "plastic", "roughplastic", "roughdielectric", "thindielectric",
                                       "microfacet", "null" };
    static const char* emitterNames[] = { "none", "area", "envmap", "point", "spot" };

    size_t withUVs = 0, withNormals = 0;
    for (const Triangle& t : s.triangles) {
        withUVs     += t.has_uvs;
        withNormals += t.has_normals;
    }

    std::map<std::string, int> bsdfCount, emitterCount;
    int albedoTex = 0, specularTex = 0, normalTex = 0, bumpTex = 0, twoSided = 0;
    for (const Material& m : s.materials) {
        ++bsdfCount[(size_t)m.type < std::size(bsdfNames) ? bsdfNames[m.type] : "?"];
        albedoTex   += m.albedoTex >= 0;
        specularTex += m.specularTex >= 0;
        normalTex   += m.normalTex >= 0;
        bumpTex     += m.bumpTex >= 0;
        twoSided    += m.twoSided;
    }
    for (const Emitter& e : s.emitters)
        ++emitterCount[(size_t)e.type < std::size(emitterNames) ? emitterNames[(size_t)e.type] : "?"];

    printf("\nScene %s (loaded in %.0f ms)\n", fs::path(xmlPath).filename().string().c_str(), loadMs);
    printf("  Geometry   %zu triangles rendered, %zu stored in %zu meshes, %zu instances "
           "(with UVs %zu, with vertex normals %zu)\n",
           s.renderedTriangleCount(), s.triangles.size(), s.meshes.size(), s.instances.size(),
           withUVs, withNormals);
    printf("  Materials  %zu: %s\n", s.materials.size(), countList(bsdfCount).c_str());
    printf("             textured: albedo %d, specular %d, normal %d, bump %d; two-sided %d\n",
           albedoTex, specularTex, normalTex, bumpTex, twoSided);
    printf("  Textures   %zu, %.1f M texels (%.0f MB)\n", s.textures.size(),
           s.texels.size() / 1e6, s.texels.size() * sizeof(uint32_t) / (1024.0 * 1024.0));
    printf("  Emitters   %zu: %s\n", s.emitters.size(), s.emitters.empty() ? "none" : countList(emitterCount).c_str());
    if (!s.media.empty()) {
        int boundaries = 0;
        for (const MeshInstance& inst : s.instances)
            boundaries += inst.medium.isMediumTransition();
        const std::string cameraIn = s.cameraMedium >= 0 ? "medium " + std::to_string(s.cameraMedium) : "vacuum";
        printf("  Media      %zu homogeneous, %d boundary meshes, camera in %s\n",
               s.media.size(), boundaries, cameraIn.c_str());
    }
    if (s.environmentId >= 0) {
        const Emitter& env = s.emitters[s.environmentId];
        const Texture& img = s.textures[env.envmap.textureId];
        printf("  Sky        envmap %dx%d, scale %.3g\n", img.width, img.height, env.envmap.scale.x);
    }
    if (s.hasCamera)
        printf("  Camera     vertical fov %.2f deg, film %dx%d, aperture %.3g, focus %.3g\n",
               s.camFov, s.filmWidth, s.filmHeight, s.camAperture, s.camFocusDistance);
    if (s.hasCamera && (s.camLensEffects.distorts() || s.camLensEffects.chromatic())) {
        const LensEffects& e = s.camLensEffects;
        printf("  Lens       distortion k1 %.3g k2 %.3g, lateral %.3g/%.3g/%.3g, axial %.3g/%.3g/%.3g\n",
               e.k1, e.k2, e.lateral.x, e.lateral.y, e.lateral.z, e.axial.x, e.axial.y, e.axial.z);
    }
    if (!s.hasCamera)
        printf("  Camera     none in the file\n");

    if (s.sampleCount > 0 || s.maxDepth != 0 || !s.integrator.empty())
        printf("  Render     integrator %s, spp %d, max depth %d\n",
               s.integrator.empty() ? "-" : s.integrator.c_str(), s.sampleCount, s.maxDepth);

    if (!s.warnings.empty()) {
        printf("  Warnings\n");
        for (const std::string& w : s.warnings)
            printf("    - %s\n", w.c_str());
    }
    fflush(stdout);
}

// ---------------------------------------------------------------------------
// Upload to the GPU
// ---------------------------------------------------------------------------

// Half the diagonal of the world-space bounds of every instance's triangles.
// The envmap places its light samples beyond it.
static float computeSceneRadius(const LoadedScene& s) {
    std::vector<AABB> meshBoxes(s.meshes.size());
    for (size_t m = 0; m < s.meshes.size(); ++m) {
        const Mesh& mesh = s.meshes[m];
        for (uint32_t i = 0; i < mesh.triangleCount; ++i) {
            const Triangle& t = s.triangles[mesh.triangleStart + i];
            meshBoxes[m].expand(t.p0);
            meshBoxes[m].expand(t.p1);
            meshBoxes[m].expand(t.p2);
        }
    }

    // Corners of each instance's mesh box, moved to world space
    AABB box;
    for (const MeshInstance& inst : s.instances) {
        const AABB& local = meshBoxes[inst.meshId];
        if (local.min.x > local.max.x)
            continue;
        for (int c = 0; c < 8; ++c) {
            const Point3f corner((c & 1) ? local.max.x : local.min.x,
                                (c & 2) ? local.max.y : local.min.y,
                                (c & 4) ? local.max.z : local.min.z);
            box.expand(inst.toWorld * corner);
        }
    }
    if (box.min.x > box.max.x)
        return 1.f;
    return fmaxf(0.5f * length(box.max - box.min), 1e-3f);
}

// Which light NEE picks; uniform for now
static void uploadEmitterDistribution(const LoadedScene& s, Scene& scene) {
    std::vector<float> weights(s.emitters.size(), 1.f);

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
    const uint32_t width  = (uint32_t)image.width;
    const uint32_t height = (uint32_t)image.height;

    std::vector<float> weights(width * height);
    for (uint32_t row = 0; row < height; ++row) {
        const float sinTheta = sinf(((float)row + 0.5f) / height * (float)M_PI);

        for (uint32_t column = 0; column < width; ++column) {
            const uint32_t pixel = row * width + column;
            const Color3f  texel = decodeTexel(s.texels[image.offset + pixel], image.format);
            weights[pixel] = getLuminance(texel) * sinTheta;
        }
    }

    DiscreteDistribution2D dist;
    dist.build(weights.data(), width, height);
    scene.setEnvmapDistribution(dist);
    delete[] dist.marginal;
    delete[] dist.conditional;
}

// One BLAS per mesh, all stored in one node array, and a TLAS over the instances
static void uploadBVH(const LoadedScene& s, Scene& scene) {
    std::vector<BVHNode>  blasNodes;
    std::vector<uint32_t> blasIndices;
    std::vector<Mesh>     meshes = s.meshes;   // copy, to fill bvhStart

    for (Mesh& mesh : meshes) {
        if (mesh.triangleCount == 0)
            continue;

        BVH bvh;
        bvh.buildBVH(&s.triangles[mesh.triangleStart], mesh.triangleCount);

        // This mesh's nodes go after the nodes already in blasNodes
        mesh.bvhStart = (uint32_t)blasNodes.size();

        // The BVH was built with indices local to this mesh; make them index the shared arrays
        for (uint32_t i = 0; i < bvh.nodeCount; i++) {
            bvh.nodes[i].leftNode      += mesh.bvhStart;
            bvh.nodes[i].firstTriIndex += mesh.triangleStart;
        }
        for (uint32_t i = 0; i < mesh.triangleCount; i++)
            bvh.indices[i] += mesh.triangleStart;

        blasNodes.insert(blasNodes.end(), bvh.nodes, bvh.nodes + bvh.nodeCount);
        blasIndices.insert(blasIndices.end(), bvh.indices, bvh.indices + mesh.triangleCount);

        delete[] bvh.nodes;
        delete[] bvh.indices;
    }

    scene.setMeshes(meshes.data(), (uint32_t)meshes.size());
    scene.setBLASNodes(blasNodes.data(), (uint32_t)blasNodes.size());
    scene.setBLASIndices(blasIndices.data(), (uint32_t)blasIndices.size());

    // The TLAS is built over each instance's BLAS bounds moved to world space
    std::vector<AABB> boxes(s.instances.size());

    for (size_t i = 0; i < s.instances.size(); ++i) {
        const MeshInstance& inst = s.instances[i];
        if (meshes[inst.meshId].triangleCount == 0) {
            boxes[i].expand(inst.toWorld * Point3f(0.f));   // no BLAS: a point box keeps the centroid finite
            continue;
        }
        const AABB& local = blasNodes[meshes[inst.meshId].bvhStart].aabb;
        for (int c = 0; c < 8; ++c) {
            const Point3f corner((c & 1) ? local.max.x : local.min.x,
                                (c & 2) ? local.max.y : local.min.y,
                                (c & 4) ? local.max.z : local.min.z);
            boxes[i].expand(inst.toWorld * corner);
        }
    }

    std::vector<Point3f> centroids(boxes.size());
    for (size_t i = 0; i < boxes.size(); ++i)
        centroids[i] = (boxes[i].min + boxes[i].max) * 0.5f;

    BVH tlas;
    if (!boxes.empty())
        tlas.build(boxes.data(), centroids.data(), (uint32_t)boxes.size());

    scene.setTLAS(tlas, (uint32_t)boxes.size());

    delete[] tlas.nodes;
    delete[] tlas.indices;
}

void LoadedScene::upload(Scene& scene) const {
    scene.clear();

    scene.setTriangles(triangles.data(), (uint32_t)triangles.size());
    scene.setMaterials(materials.data(), (uint32_t)materials.size());
    scene.setInstances(instances.data(), (uint32_t)instances.size());
    scene.setMedia    (media.data(),     (uint32_t)media.size());
    scene.setTextures (textures.data(),  (uint32_t)textures.size(), texels.data(), (uint32_t)texels.size());

    std::vector<Emitter> gpuEmitters = emitters;
    if (environmentId >= 0 && gpuEmitters[environmentId].type == EmitterType::Envmap)
        gpuEmitters[environmentId].envmap.sceneRadius = computeSceneRadius(*this);
    scene.setEmitters(gpuEmitters.data(), (uint32_t)gpuEmitters.size());

    scene.cameraMedium  = cameraMedium;
    scene.environmentId = environmentId;

    uploadEmitterDistribution(*this, scene);
    uploadEnvmapDistribution(*this, scene);

    scene.optix.build(triangles.data(), meshes.data(), (uint32_t)meshes.size(),
                      instances.data(), (uint32_t)instances.size());
    uploadBVH(*this, scene);
}

} // namespace futaba
