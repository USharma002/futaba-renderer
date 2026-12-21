#include "scene_parser.h"
#include "xml_reader.h"
#include "ply_loader.h"
#include "image_loader.h"
#include "nvdb_loader.h"
#include "blackbody.h"
#include "material_builders.h"
#include "shape_builders.h"
#include "emitter_builders.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace fs = std::filesystem;

namespace futaba {

// The last <transform> child of node, or identity
static Matrix4f parseToWorld(const pugi::xml_node& node) {
    Matrix4f toWorld;
    for (const pugi::xml_node& child : node.children("transform"))
        toWorld = parseTransform(child);
    return toWorld;
}

static pugi::xml_node findVolume(const pugi::xml_node& mediumNode, const std::string& name) {
    for (const pugi::xml_node& child : mediumNode.children("volume"))
        if (std::string(child.attribute("name").value()) == name)
            return child;
    return pugi::xml_node();
}

void SceneParser::collectIds(const pugi::xml_node& root) {
    for (const pugi::xml_node& node : root.children()) {
        const std::string id = node.attribute("id").value();
        const std::string tag = node.name();
        const std::string type = node.attribute("type").value();
        if (id.empty())
            continue;

        if (tag == "bsdf")
            m_bsdfNodes[id] = node;
        else if (tag == "texture")
            m_textureNodes[id] = node;
        else if (tag == "medium")
            m_mediumNodes[id] = node;
        else if (tag == "shape" && type == "shapegroup")
            m_shapeGroupNodes[id] = node;
    }
}

// Top-level <bsdf> and <texture> elements are only loaded when something refers to them
void SceneParser::parseTopLevel(const pugi::xml_node& node) {
    const std::string tag = node.name();
    const std::string type = node.attribute("type").value();

    if (tag == "shape" && type == "shapegroup") {
        return;
    } else if (tag == "shape" && type == "instance") {
        parseInstance(node);
    } else if (tag == "shape" || tag == "mesh") {
        ShapeDef shape;
        if (parseShape(node, false, shape))
            addInstance(shape, Matrix4f());
    } else if (tag == "camera" || tag == "sensor") {
        parseCamera(node);
    } else if (tag == "sampler") {
        parseSampler(node);
    } else if (tag == "integrator") {
        parseIntegrator(node);
    } else if (tag == "emitter" && type == "area") {
        warn("An area emitter must be inside a shape, ignored.");
    } else if (tag == "emitter") {
        parseEmitter(node);
    } else if (tag == "medium") {
        parseMedium(node);
    }
}

// References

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

// Textures

static Color3f meanColor(const std::vector<uint32_t>& pixels, TexelFormat format) {
    double sum[3] = { 0.0, 0.0, 0.0 };
    for (uint32_t word : pixels) {
        const Color3f p = decodeTexel(word, format);
        sum[0] += p.x;
        sum[1] += p.y;
        sum[2] += p.z;
    }
    const double n = (double)std::max<size_t>(pixels.size(), 1);
    return Color3f((float)(sum[0] / n), (float)(sum[1] / n), (float)(sum[2] / n));
}

void SceneParser::decodeImagesAhead(const pugi::xml_node& root) {
    std::vector<std::string> files;
    std::unordered_set<std::string> seen;
    for (const pugi::xpath_node& found : root.select_nodes(".//texture | .//emitter")) {
        const pugi::xml_node node = found.node();
        const std::string tag = node.name();
        const std::string type = node.attribute("type").value();
        const bool bitmap = tag == "texture" && (type.empty() || type == "bitmap");
        const bool envmap = tag == "emitter" && type == "envmap";
        if (!bitmap && !envmap)
            continue;
        try {
            const std::string filename = parseProperties(node).getString("filename", "");
            if (filename.empty())
                continue;
            const std::string file = (m_baseDir / filename).string();
            if (seen.insert(file).second)
                files.push_back(file);
        } catch (const std::exception&) {
            continue;
        }
    }

    std::vector<DecodedImage> decoded(files.size());
    std::atomic<size_t> nextFile = 0;
    auto decodeFiles = [&]() {
        for (size_t i = nextFile++; i < files.size(); i = nextFile++) {
            try {
                futaba::loadImage(files[i], false, decoded[i].width, decoded[i].height, decoded[i].pixels, decoded[i].format);
                decoded[i].mean = meanColor(decoded[i].pixels, decoded[i].format);
            } catch (const std::exception& e) {
                decoded[i].error = e.what();
            }
        }
    };

    const size_t threadCount = std::min<size_t>(std::max(1u, std::thread::hardware_concurrency()), files.size());
    std::vector<std::thread> threads;
    for (size_t t = 0; t < threadCount; ++t)
        threads.emplace_back(decodeFiles);
    for (std::thread& thread : threads)
        thread.join();

    for (size_t i = 0; i < files.size(); ++i)
        m_decodedImages[files[i]] = std::move(decoded[i]);
}

// A bitmap texture over the image's pixels, which are appended to LoadedScene::texels once per file
Texture SceneParser::loadImage(const fs::path& file, bool raw) {
    const std::string key = file.string() + (raw ? "|raw" : "");
    if (const auto it = m_images.find(key); it != m_images.end())
        return it->second;

    Texture image;
    std::vector<uint32_t> pixels;
    if (const auto it = m_decodedImages.find(file.string()); it != m_decodedImages.end()) {
        DecodedImage decoded = std::move(it->second);
        m_decodedImages.erase(it);
        if (!decoded.error.empty())
            throw std::runtime_error(decoded.error);
        image.width = decoded.width;
        image.height = decoded.height;
        pixels = std::move(decoded.pixels);
        image.format = raw && decoded.format == TexelFormat::SRGB8 ? TexelFormat::Linear8 : decoded.format;
        image.mean = image.format == decoded.format ? decoded.mean : meanColor(pixels, image.format);
    } else {
        futaba::loadImage(file.string(), raw, image.width, image.height, pixels, image.format);
        image.mean = meanColor(pixels, image.format);
    }
    image.offset = (uint32_t)m_out.texels.size();

    m_out.texels.insert(m_out.texels.end(), pixels.begin(), pixels.end());
    m_images[key] = image;
    return image;
}

int SceneParser::addTexture(const Texture& texture) {
    m_out.textures.push_back(texture);
    return (int)m_out.textures.size() - 1;
}

// <texture type="bitmap|checkerboard"> or <ref id="..."/>. Returns the texture id, or -1.
// raw skips sRGB decoding (normal and bump maps).
int SceneParser::parseTexture(const pugi::xml_node& ref, bool raw) {
    const pugi::xml_node node = follow(ref, m_textureNodes, "texture");
    const std::string type = node.attribute("type") ? node.attribute("type").value() : "bitmap";
    const PropertyList props = parseProperties(node);

    Texture tex;
    if (type == "bitmap") {
        tex = loadImage(m_baseDir / props.getString("filename"), raw || props.getBoolean("raw", false));
        tex.bilinear = props.getString("filter_type", "bilinear") != "nearest";

        const std::string wrap = props.getString("wrap_mode", "repeat");
        if (wrap == "mirror")
            tex.wrap = WrapMode::Mirror;
        else if (wrap == "clamp")
            tex.wrap = WrapMode::Clamp;
    } else if (type == "checkerboard") {
        tex.type = TextureType::Checkerboard;
        tex.color0 = props.getColor("color0", Color3f(0.4f));
        tex.color1 = props.getColor("color1", Color3f(0.2f));
        tex.mean = (tex.color0 + tex.color1) * 0.5f;
    } else {
        warn("Texture type '" + type + "' is not supported, ignored.");
        return -1;
    }

    for (const pugi::xml_node& child : node.children("transform")) {
        if (std::string(child.attribute("name").value()) != "to_uv")
            continue;
        const Matrix4f M = parseTransform(child);
        tex.uvScale = Point2f(M.m[0][0], M.m[1][1]);
        tex.uvCross = Point2f(M.m[0][1], M.m[1][0]);
        tex.uvOffset = Point2f(M.m[0][3], M.m[1][3]);
    }
    return addTexture(tex);
}

// BSDFs

// <bsdf type="..."> or <ref id="..."/>. The wrappers twosided, mask, bumpmap and normalmap
// load the BSDF inside them and add their flag or texture to it.
Material SceneParser::parseBsdf(const pugi::xml_node& node, int depth) {
    if (depth > 8)
        throw std::runtime_error("BSDF references nest too deeply");

    if (std::string(node.name()) == "ref") {
        const std::string id = attr(node, "id");
        if (const auto loaded = m_materials.find(id); loaded != m_materials.end())
            return loaded->second;
        const Material material = parseBsdf(follow(node, m_bsdfNodes, "BSDF"), depth);
        m_materials[id] = material;
        return material;
    }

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
        m.opacity = parseProperties(node).getFloat("opacity", 1.f);
    if (type == "bumpmap")
        m.bumpScale = parseProperties(node).getFloat("scale", 1.f);

    for (const pugi::xml_node& child : node.children()) {
        if (!isTexture(child))
            continue;
        if (type == "mask" && attr(child, "name") == "opacity")
            m.opacityTex = parseTexture(child, true);
        if (type == "normalmap")
            m.normalTex = parseTexture(child, true);
        if (type == "bumpmap")
            m.bumpTex = parseTexture(child, true);
    }
    return m;
}

// A <texture name="..."> inside a BSDF replaces the parameter of that name
void SceneParser::setBsdfTexture(Material& m, const std::string& bsdfType, const pugi::xml_node& node) {
    const std::string name = node.attribute("name").value();

    if (name == "albedo" || name == "reflectance" || name == "diffuse_reflectance" ||
        name == "diffuseReflectance" || name == "kd" || name == "base_color") {
        m.albedoTex = parseTexture(node);
        if (m.albedoTex >= 0)
            m.albedo = m_out.textures[m.albedoTex].mean;
    } else if (name == "specular_reflectance" || name == "specularReflectance") {
        m.specularTex = parseTexture(node);
        if (m.specularTex >= 0)
            m.specularReflectance = m_out.textures[m.specularTex].mean;
    } else if (name == "specular_transmittance" || name == "specularTransmittance" || name == "transmittance") {
        m.transmissionTex = parseTexture(node);
        if (m.transmissionTex >= 0)
            m.specularTransmittance = m_out.textures[m.transmissionTex].mean;
    } else if (name == "alpha") {
        m.alphaTex = parseTexture(node, true);
        if (m.alphaTex >= 0) {
            m.alphaU = m.alphaV = m_out.textures[m.alphaTex].mean.x;
            if (m.type == BSDF_ID_ROUGH_PLASTIC)
                precomputeRoughPlastic(m);
        }
    } else if (name == "normalmap") {
        m.normalTex = parseTexture(node, true);
    } else {
        warn("Texture '" + name + "' on BSDF '" + bsdfType + "' is not supported, ignored.");
    }
}

// Emitters

// <emitter type="..."> inside a shape (area) or at the top level (point, spot, directional,
// constant, envmap). Returns its index in LoadedScene::emitters, or -1.
int SceneParser::parseEmitter(const pugi::xml_node& node) {
    const std::string type = attr(node, "type");
    const PropertyList props = parseProperties(node);

    Emitter e;
    if (!makeEmitter(type, props, parseToWorld(node), e, m_out.warnings))
        return -1;

    if (e.type == EmitterType::Envmap) {
        if (m_out.environmentId >= 0) {
            warn("More than one environment emitter; only the first is used.");
            return -1;
        }

        // A constant environment is a 1x1 white image scaled by its radiance
        Texture tex;
        if (type == "constant") {
            tex.format = TexelFormat::Linear8;
            tex.offset = (uint32_t)m_out.texels.size();
            tex.width = 1;
            tex.height = 1;
            tex.mean = Color3f(1.f);
            m_out.texels.push_back(0x00FFFFFFu);
        } else {
            tex = loadImage(m_baseDir / props.getString("filename"), false);
        }
        e.envmap.textureId = addTexture(tex);
    }

    for (const pugi::xml_node& child : node.children()) {
        if (!isTexture(child))
            continue;
        const std::string name = child.attribute("name").value();
        if (e.type == EmitterType::Area && name == "radiance") {
            e.area.textureId = parseTexture(child);
            if (e.area.textureId >= 0)
                e.area.radiance = m_out.textures[e.area.textureId].mean;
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

// Media

// <medium type="homogeneous|heterogeneous"> or <ref id="..."/>
int SceneParser::parseMedium(const pugi::xml_node& ref) {
    const pugi::xml_node node = follow(ref, m_mediumNodes, "medium");
    const std::string id = node.attribute("id").value();
    if (!id.empty() && m_mediumIds.count(id))
        return m_mediumIds[id];

    const std::string type = attr(node, "type");
    if (type != "homogeneous" && type != "heterogeneous")
        throw std::runtime_error("Medium type '" + type + "' is not supported yet");

    const PropertyList props = parseProperties(node);
    const float scale = props.getFloat("scale", 1.f);
    const Color3f albedo = getSpectrum(props, "albedo", Color3f(0.75f));
    if (!std::isfinite(scale) || scale < 0.f)
        throw std::runtime_error("Medium scale must be finite and nonnegative");
    for (int i = 0; i < 3; ++i)
        if (!(albedo[i] >= 0.f && albedo[i] <= 1.f))
            throw std::runtime_error("Medium albedo must be in [0, 1]");

    Medium medium;
    if (type == "homogeneous") {
        const Color3f sigma_t = getSpectrum(props, "sigma_t", Color3f(1.f)) * scale;
        for (int i = 0; i < 3; ++i)
            if (!std::isfinite(sigma_t[i]) || sigma_t[i] < 0.f)
                throw std::runtime_error("Medium extinction must be finite and nonnegative");
        medium.sigma_s = albedo * sigma_t;
        medium.sigma_a = (Color3f(1.f) - albedo) * sigma_t;
    } else {
        medium.type = MEDIUM_ID_GRID;
        medium.sigma_s = albedo * scale;
        medium.sigma_a = (Color3f(1.f) - albedo) * scale;

        const pugi::xml_node densityNode = findVolume(node, "sigma_t");
        if (!densityNode)
            throw std::runtime_error("A heterogeneous medium needs <volume name=\"sigma_t\" type=\"gridvolume\">");
        medium.grid = parseGridVolume(densityNode, "density");

        if (const pugi::xml_node temperatureNode = findVolume(node, "temperature"))
            medium.emission = parseBlackbodyEmission(temperatureNode, props);
    }

    if (const pugi::xml_node phase = node.child("phase")) {
        const std::string phaseType = attr(phase, "type");
        if (phaseType == "hg") {
            medium.phase.type = PHASE_ID_HG;
            medium.phase.g = getSpectrum(parseProperties(phase), "g", Color3f(0.8f));
        } else if (phaseType != "isotropic") {
            warn("Phase function '" + phaseType + "' is not supported, isotropic used.");
        }
    }

    m_out.media.push_back(medium);
    const int mediumId = (int)m_out.media.size() - 1;
    if (!id.empty())
        m_mediumIds[id] = mediumId;
    return mediumId;
}

// <volume type="gridvolume"> from a NanoVDB file
DensityGrid SceneParser::parseGridVolume(const pugi::xml_node& volumeNode, const std::string& defaultGridName) {
    if (attr(volumeNode, "type") != "gridvolume")
        throw std::runtime_error("Volume type '" + attr(volumeNode, "type") + "' is not supported");

    const PropertyList props = parseProperties(volumeNode);
    const DenseVolume volume = loadNanoVDB((m_baseDir / props.getString("filename")).string(),
                                           props.getString("grid", defaultGridName));
    const Matrix4f gridToWorld = parseToWorld(volumeNode) * volume.gridToWorld;

    AABB gridBox;
    gridBox.expand(Point3f(0.f));
    gridBox.expand(Point3f((float)volume.resolution.x, (float)volume.resolution.y, (float)volume.resolution.z));

    DensityGrid grid;
    grid.offset = (uint32_t)m_out.densities.size();
    grid.resolution = volume.resolution;
    grid.worldToGrid = gridToWorld.inverse();
    grid.bounds = gridBox.transformed(gridToWorld);
    for (float value : volume.values) {
        if (!std::isfinite(value) || (defaultGridName == "density" && value < 0.f))
            throw std::runtime_error("Invalid voxel in " + defaultGridName + " grid");
        grid.maxDensity = std::max(grid.maxDensity, value);
    }

    m_out.densities.insert(m_out.densities.end(), volume.values.begin(), volume.values.end());
    return grid;
}

// <volume name="temperature" type="gridvolume">, in kelvin after temperature_offset and temperature_scale
BlackbodyEmission SceneParser::parseBlackbodyEmission(const pugi::xml_node& volumeNode, const PropertyList& mediumProps) {
    constexpr int tableSize = 1024;

    BlackbodyEmission emission;
    emission.temperature = parseGridVolume(volumeNode, "temperature");
    emission.scale = mediumProps.getFloat("emission_scale", 1.f);
    emission.temperatureOffset = mediumProps.getFloat("temperature_offset", 0.f);
    emission.temperatureScale = mediumProps.getFloat("temperature_scale", 1.f);

    const float hottest = (emission.temperature.maxDensity - emission.temperatureOffset) * emission.temperatureScale;
    if (hottest <= 100.f) {
        warn("The temperature grid never exceeds 100 K, so the medium emits no light.");
        return emission;
    }

    emission.enabled = true;
    emission.tableOffset = (uint32_t)m_out.blackbody.size();
    emission.tableSize = tableSize;
    emission.tableMaxKelvin = hottest;
    for (int i = 0; i < tableSize; ++i)
        m_out.blackbody.push_back(blackbodyColour(hottest * (float)i / (float)(tableSize - 1)));
    return emission;
}

void SceneParser::setShapeMedium(MediumInterface& medium, const pugi::xml_node& node) {
    const std::string side = attr(node, "name");
    if (side == "interior")
        medium.inside = parseMedium(node);
    else if (side == "exterior")
        medium.outside = parseMedium(node);
    else
        warn("A medium on a shape needs name=\"interior\" or \"exterior\", ignored.");
}

// Shapes and instances

// <mesh type="obj"> (Nori) or <shape type="obj|ply|rectangle|cube|sphere|disk|cylinder"> (Mitsuba),
// with a transform, a BSDF, an area emitter and interior/exterior media as children.
// Returns false if the shape type is not supported.
bool SceneParser::parseShape(const pugi::xml_node& node, bool inGroup, ShapeDef& shape) {
    const std::string type = attr(node, "type");
    if (type != "obj" && type != "ply" && !isBuiltinShape(type)) {
        warn("Shape type '" + type + "' is not supported" + (inGroup ? " in a shapegroup" : " yet") + ", skipped.");
        return false;
    }

    Material material = makeMaterial("diffuse", PropertyList(), m_out.warnings);
    bool hasBsdf = false;

    shape.toWorld = Matrix4f();
    shape.emitterId = -1;
    shape.medium = MediumInterface();

    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();

        if (tag == "transform") {
            shape.toWorld = parseTransform(child);
        } else if (tag == "bsdf" || refersTo(child, m_bsdfNodes)) {
            material = parseBsdf(child);
            hasBsdf = true;
        } else if (tag == "medium" || refersTo(child, m_mediumNodes)) {
            setShapeMedium(shape.medium, child);
        } else if (tag == "emitter") {
            const std::string emitterType = attr(child, "type");
            if (emitterType != "area")
                warn("Emitter '" + emitterType + "' inside a shape is not supported, ignored.");
            else if (inGroup)
                warn("Emitters inside a shapegroup are not supported, ignored.");
            else
                shape.emitterId = parseEmitter(child);
        } else if (tag == "ref") {
            warn("Reference '" + attr(child, "id") + "' is not a BSDF or a medium, ignored.");
        }
    }

    // Mitsuba gives a light without a BSDF a black surface, Nori a 0.5 diffuse one
    if (!hasBsdf && shape.emitterId >= 0 && std::string(node.name()) == "shape")
        material.albedo = Color3f(0.f);

    m_out.materials.push_back(material);
    shape.materialId = (int)m_out.materials.size() - 1;
    shape.meshId = shapeMesh(type, parseProperties(node));
    return true;
}

// The mesh id for a shape. A file loaded before with the same options is reused, so
// shapes that differ only in material or to_world share their triangles.
int SceneParser::shapeMesh(const std::string& type, const PropertyList& props) {
    if (isBuiltinShape(type))
        return addMesh(loadShapeMesh(type, props));

    const bool flip = props.getBoolean("flip_normals", false);
    const bool faceNormals = props.getBoolean("face_normals", props.getBoolean("faceNormals", false));
    const std::string file = (m_baseDir / props.getString("filename")).lexically_normal().string();
    const std::string key = type + "|" + file + "|" + (flip ? "flip" : "") + "|" + (faceNormals ? "face" : "");

    if (const auto it = m_meshIds.find(key); it != m_meshIds.end())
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

// A face corner's position, normal and texcoord indices. Corners with all three equal share a vertex.
struct Corner {
    int position, normal, texcoord;
    bool operator==(const Corner& other) const {
        return position == other.position && normal == other.normal && texcoord == other.texcoord;
    }
};

struct CornerHash {
    size_t operator()(const Corner& c) const {
        return (size_t)c.position * 73856093u ^ (size_t)c.normal * 19349663u ^ (size_t)c.texcoord * 83492791u;
    }
};

static void appendVertex(LoadedScene& out, const OBJMesh& obj, const Corner& c, bool hasNormals, bool hasTexcoords) {
    out.vertexPositions.push_back(obj.positions[c.position]);
    out.vertexNormals.push_back(hasNormals ? obj.normals[c.normal] : Vector3f(0.f));
    out.vertexTexcoords.push_back(hasTexcoords ? obj.texcoords[c.texcoord] : Point2f(0.f));
}

// Object-space vertices and faces, shared by every instance of the mesh. Returns the mesh's index.
// The mesh has normals or texcoords only if every corner has them.
int SceneParser::addMesh(const OBJMesh& obj) {
    const size_t cornerCount = obj.vertexIndex.size();
    bool hasNormals = cornerCount > 0;
    bool hasTexcoords = cornerCount > 0 && !obj.texcoordIndex.empty();
    for (size_t i = 0; i < cornerCount; ++i) {
        hasNormals = hasNormals && obj.normalIndex[i] >= 0;
        hasTexcoords = hasTexcoords && obj.texcoordIndex[i] >= 0;
    }

    // PLY files and built-in shapes index normals and texcoords with the position index
    bool sharedIndices = (!hasNormals || obj.normals.size() >= obj.positions.size()) &&
                         (!hasTexcoords || obj.texcoords.size() >= obj.positions.size());
    for (size_t i = 0; i < cornerCount; ++i) {
        if ((hasNormals && obj.normalIndex[i] != obj.vertexIndex[i]) ||
            (hasTexcoords && obj.texcoordIndex[i] != obj.vertexIndex[i])) {
            sharedIndices = false;
            break;
        }
    }

    Mesh mesh;
    mesh.vertexOffset       = (uint32_t)m_out.vertexPositions.size();
    mesh.faceOffset         = (uint32_t)m_out.faces.size();
    mesh.faceCount          = (uint32_t)obj.triangleCount();
    mesh.hasVertexNormals   = hasNormals;
    mesh.hasVertexTexcoords = hasTexcoords;
    mesh.bvhStart           = 0;

    std::vector<int> cornerVertex(cornerCount);
    if (sharedIndices) {
        for (int i = 0; i < (int)obj.positions.size(); ++i)
            appendVertex(m_out, obj, Corner{ i, i, i }, hasNormals, hasTexcoords);
        for (size_t i = 0; i < cornerCount; ++i)
            cornerVertex[i] = obj.vertexIndex[i];
    } else {
        std::unordered_map<Corner, int, CornerHash> vertexOf;
        for (size_t i = 0; i < cornerCount; ++i) {
            const Corner c{ obj.vertexIndex[i], hasNormals ? obj.normalIndex[i] : -1,
                            hasTexcoords ? obj.texcoordIndex[i] : -1 };
            auto found = vertexOf.find(c);
            if (found == vertexOf.end()) {
                found = vertexOf.emplace(c, (int)vertexOf.size()).first;
                appendVertex(m_out, obj, c, hasNormals, hasTexcoords);
            }
            cornerVertex[i] = found->second;
        }
    }
    mesh.vertexCount = (uint32_t)(m_out.vertexPositions.size() - mesh.vertexOffset);

    for (size_t i = 0; i < obj.triangleCount(); ++i)
        m_out.faces.push_back(Vector3i(cornerVertex[3 * i], cornerVertex[3 * i + 1], cornerVertex[3 * i + 2]));

    m_out.meshes.push_back(mesh);
    return (int)m_out.meshes.size() - 1;
}

// Places a shape in the world. parentToWorld is the instance's transform, or identity.
void SceneParser::addInstance(const ShapeDef& shape, const Matrix4f& parentToWorld) {
    MeshInstance inst;
    inst.meshId = (uint32_t)shape.meshId;
    inst.materialId = shape.materialId;
    inst.emitterId = shape.emitterId;
    inst.medium = shape.medium;

    // A shape inside a shapegroup has its own to_world, applied before the instance's
    inst.toWorld = parentToWorld * shape.toWorld;
    const float axisLengths = length(inst.toWorld * Vector3f(1.f, 0.f, 0.f)) *
                              length(inst.toWorld * Vector3f(0.f, 1.f, 0.f)) *
                              length(inst.toWorld * Vector3f(0.f, 0.f, 1.f));
    if (std::abs(inst.toWorld.determinant()) <= 1e-7f * axisLengths)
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
        const std::string tag = child.name();
        const std::string type = child.attribute("type").value();
        if (tag != "shape" && tag != "mesh")
            continue;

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
    const std::string groupId = node.child("ref").attribute("id").value();

    const std::vector<ShapeDef>* shapes = parseShapeGroup(groupId);
    if (!shapes) {
        warn("Instance of unknown shapegroup '" + groupId + "', skipped.");
        return;
    }

    const Matrix4f toWorld = parseToWorld(node);
    for (const ShapeDef& shape : *shapes)
        addInstance(shape, toWorld);
}

// Camera and render settings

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
        } else {
            std::string text = props.getString("focal_length");
            if (text.size() > 2 && text.compare(text.size() - 2, 2, "mm") == 0)
                text.resize(text.size() - 2);
            focalLength = parseFloat(text);
        }

        const float diagonal35mm = std::sqrt(36.f * 36.f + 24.f * 24.f);
        fov = radToDeg(2.f * std::atan(diagonal35mm / (2.f * focalLength)));
        axis = "diagonal";
    } else {
        fov = props.getFloat("fov", nori ? 30.f : 45.f);
        axis = props.getString("fov_axis", "x");
    }

    if (axis == "smaller")
        axis = aspect > 1.f ? "y" : "x";
    if (axis == "larger")
        axis = aspect > 1.f ? "x" : "y";

    float tanHalfY = std::tan(degToRad(fov) * 0.5f);
    if (axis == "x")
        tanHalfY /= aspect;
    else if (axis == "diagonal")
        tanHalfY /= std::sqrt(aspect * aspect + 1.f);
    else if (axis != "y")
        throw std::runtime_error("Unknown fov_axis '" + axis + "'");

    return radToDeg(2.f * std::atan(tanHalfY));
}

// <camera type="perspective"> (Nori) or <sensor type="perspective|thinlens"> (Mitsuba),
// with a transform, a film and a sampler as children
void SceneParser::parseCamera(const pugi::xml_node& node) {
    const PropertyList props = parseProperties(node);
    const bool nori = std::string(node.name()) == "camera";

    Matrix4f toWorld;
    PropertyList film;
    for (const pugi::xml_node& child : node.children()) {
        const std::string tag = child.name();
        if (tag == "transform")
            toWorld = parseTransform(child);
        else if (tag == "film")
            film = parseProperties(child);
        else if (tag == "sampler")
            parseSampler(child);
    }

    m_out.filmWidth = props.getInteger("width", film.getInteger("width", nori ? 1280 : 768));
    m_out.filmHeight = props.getInteger("height", film.getInteger("height", nori ? 720 : 576));
    m_out.camFov = computeVerticalFov(props, (float)m_out.filmWidth / (float)m_out.filmHeight, nori);

    if (attr(node, "type") == "thinlens") {
        m_out.camAperture = props.getFloat("aperture_radius", 0.f);
        m_out.camFocusDistance = props.getFloat("focus_distance", 1.f);
    }

    m_out.camLensEffects.k1 = props.getFloat("distortion_k1", 0.f);
    m_out.camLensEffects.k2 = props.getFloat("distortion_k2", 0.f);
    m_out.camLensEffects.lateral = props.getColor("chromatic_lateral", Color3f(0.f));
    m_out.camLensEffects.axial = props.getColor("chromatic_axial", Color3f(0.f));

    // The camera looks down +z in its own space
    m_out.camOrigin = toWorld * Point3f(0.f, 0.f, 0.f);
    m_out.camTarget = toWorld * Point3f(0.f, 0.f, 1.f);
    m_out.camUp = normalize(toWorld * Vector3f(0.f, 1.f, 0.f));
    m_out.hasCamera = true;
}

// <sampler> <integer name="sample_count"/> </sampler>, top level (Nori) or in the sensor (Mitsuba)
void SceneParser::parseSampler(const pugi::xml_node& node) {
    m_out.sampleCount = parseProperties(node).getInteger("sample_count", m_out.sampleCount);
}

// <integrator type="path"> <integer name="max_depth"/> </integrator>
void SceneParser::parseIntegrator(const pugi::xml_node& node) {
    m_out.integrator = attr(node, "type");
    m_out.maxDepth = parseProperties(node).getInteger("max_depth", m_out.maxDepth);
}

} // namespace futaba
