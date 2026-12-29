#include "scene_parser.h"
#include "xml_reader.h"
#include "ply_loader.h"
#include "material_builders.h"
#include "shape_builders.h"

#include <algorithm>
#include <cmath>

// SceneParser: shapes, their meshes, and instances

namespace futaba {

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

static OBJMesh loadMeshFile(const std::string& type, const std::string& file) {
    try {
        return type == "obj" ? loadOBJ(file) : loadPLY(file);
    } catch (const std::exception& e) {
        throw std::runtime_error("Cannot load mesh '" + file + "': " + e.what());
    }
}

// The mesh id for a shape. A file loaded before with the same options is reused, so
// shapes that differ only in material or to_world share their triangles.
int SceneParser::shapeMesh(const std::string& type, const PropertyList& props) {
    const bool flip = props.getBoolean("flip_normals", false);
    const bool faceNormals = props.getBoolean("face_normals", props.getBoolean("faceNormals", false));

    OBJMesh mesh;
    std::string key;
    if (isBuiltinShape(type)) {
        mesh = makeBuiltinShape(type, props);
    } else {
        const std::string file = (m_baseDir / props.getString("filename")).lexically_normal().string();
        key = file + (flip ? "|flip" : "") + (faceNormals ? "|face" : "");
        if (const auto it = m_meshIds.find(key); it != m_meshIds.end())
            return it->second;
        mesh = loadMeshFile(type, file);
    }

    if (flip)
        flipNormals(mesh);
    if (faceNormals)
        std::fill(mesh.normalIndex.begin(), mesh.normalIndex.end(), -1);

    const int id = addMesh(mesh);
    if (!key.empty())
        m_meshIds[key] = id;
    return id;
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

static bool everyCornerHas(const std::vector<int>& indices) {
    return !indices.empty() && std::all_of(indices.begin(), indices.end(), [](int index) { return index >= 0; });
}

// Object-space vertices and faces, shared by every instance of the mesh. Returns the mesh's index.
// The mesh has normals or texcoords only if every corner has them.
int SceneParser::addMesh(const OBJMesh& obj) {
    const bool hasNormals = everyCornerHas(obj.normalIndex);
    const bool hasTexcoords = everyCornerHas(obj.texcoordIndex);

    Mesh mesh;
    mesh.vertexOffset       = (uint32_t)m_out.vertexPositions.size();
    mesh.faceOffset         = (uint32_t)m_out.faces.size();
    mesh.faceCount          = (uint32_t)obj.triangleCount();
    mesh.hasVertexNormals   = hasNormals;
    mesh.hasVertexTexcoords = hasTexcoords;
    mesh.bvhStart           = 0;

    // PLY files and built-in shapes index normals and texcoords with the position index
    const bool sharedNormals = !hasNormals ||
        (obj.normals.size() >= obj.positions.size() && obj.normalIndex == obj.vertexIndex);
    const bool sharedTexcoords = !hasTexcoords ||
        (obj.texcoords.size() >= obj.positions.size() && obj.texcoordIndex == obj.vertexIndex);

    std::vector<int> cornerVertex;   // index of each corner's vertex in the mesh
    if (sharedNormals && sharedTexcoords) {
        for (int i = 0; i < (int)obj.positions.size(); ++i)
            appendVertex(m_out, obj, Corner{ i, i, i }, hasNormals, hasTexcoords);
        cornerVertex = obj.vertexIndex;
    } else {
        std::unordered_map<Corner, int, CornerHash> vertexOf;
        vertexOf.reserve(obj.positions.size());
        for (size_t i = 0; i < obj.vertexIndex.size(); ++i) {
            const Corner corner{ obj.vertexIndex[i], hasNormals ? obj.normalIndex[i] : -1,
                                 hasTexcoords ? obj.texcoordIndex[i] : -1 };
            const auto [entry, isNew] = vertexOf.try_emplace(corner, (int)vertexOf.size());
            if (isNew)
                appendVertex(m_out, obj, corner, hasNormals, hasTexcoords);
            cornerVertex.push_back(entry->second);
        }
    }
    mesh.vertexCount = (uint32_t)(m_out.vertexPositions.size() - mesh.vertexOffset);

    for (size_t i = 0; i < cornerVertex.size(); i += 3)
        m_out.faces.push_back(Vector3i(cornerVertex[i], cornerVertex[i + 1], cornerVertex[i + 2]));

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
        if (type == "gltf") {
            addGLTFToGroup(child, shapes);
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

} // namespace futaba
