#include "scene_parser.h"
#include "xml_reader.h"
#include "material_builders.h"
#include "emitter_builders.h"

#include <cmath>

// SceneParser: top level, references, BSDFs, emitters, camera and render settings.
// Textures, media and shapes are in the scene_parser_*.cpp files.

namespace futaba {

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
    } else if (tag == "shape" && type == "gltf") {
        parseGLTF(node);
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
        if (m.type == BSDF_ID_ROUGH_PLASTIC)
            precomputeRoughPlastic(m);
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
        if (m.alphaTex >= 0)
            m.alphaU = m.alphaV = m_out.textures[m.alphaTex].mean.x;
    } else if (name == "normalmap") {
        m.normalTex = parseTexture(node, true);
    } else if (m.type != BSDF_ID_PRINCIPLED || !setPrincipledTexture(m, name, node)) {
        warn("Texture '" + name + "' on BSDF '" + bsdfType + "' is not supported, ignored.");
    }
}

// Returns false if the principled BSDF has no texture of that name
bool SceneParser::setPrincipledTexture(Material& m, const std::string& name, const pugi::xml_node& node) {
    if (name == "metallic")
        setFloatTexture(m.metallicTex, m.metallic, node);
    else if (name == "roughness")
        setFloatTexture(m.roughnessTex, m.roughness, node);
    else if (name == "anisotropic")
        setFloatTexture(m.anisotropicTex, m.anisotropic, node);
    else if (name == "spec_tint")
        setFloatTexture(m.specTintTex, m.specTint, node);
    else if (name == "spec_trans")
        setFloatTexture(m.specTransTex, m.specTrans, node);
    else if (name == "sheen")
        setFloatTexture(m.sheenTex, m.sheen, node);
    else if (name == "sheen_tint")
        setFloatTexture(m.sheenTintTex, m.sheenTint, node);
    else if (name == "flatness")
        setFloatTexture(m.flatnessTex, m.flatness, node);
    else if (name == "clearcoat")
        setFloatTexture(m.clearcoatTex, m.clearcoat, node);
    else if (name == "clearcoat_gloss")
        setFloatTexture(m.clearcoatGlossTex, m.clearcoatGloss, node);
    else
        return false;
    return true;
}

void SceneParser::setFloatTexture(int& textureId, float& value, const pugi::xml_node& node) {
    textureId = parseTexture(node, true);
    if (textureId >= 0)
        value = m_out.textures[textureId].mean.x;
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

// <integrator type="path"> <integer name="max_depth"/> <integer name="rr_depth"/> </integrator>
void SceneParser::parseIntegrator(const pugi::xml_node& node) {
    m_out.integrator = attr(node, "type");
    const auto properties = parseProperties(node);
    m_out.maxDepth = properties.getInteger("max_depth", m_out.maxDepth);
    m_out.rrDepth  = properties.getInteger("rr_depth", m_out.rrDepth);
}

} // namespace futaba
