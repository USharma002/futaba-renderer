#include "ply_loader.h"
#include "text_reader.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace futaba {

namespace {

// A PLY file is a text header followed by the rows of each element:
//
//   ply
//   format binary_little_endian 1.0
//   element vertex 8                          8 rows of x y z
//   property float x
//   property float y
//   property float z
//   element face 6                            6 rows of count i0 i1 i2 ...
//   property list uchar int vertex_indices
//   end_header

enum class PlyType { Int8, UInt8, Int16, UInt16, Int32, UInt32, Float32, Float64 };

struct PlyProperty {
    std::string name;
    PlyType     type      = PlyType::Float32;
    bool        isList    = false;
    PlyType     countType = PlyType::UInt8;   // of a list's length
};

struct PlyElement {
    std::string              name;
    size_t                   count = 0;
    std::vector<PlyProperty> properties;

    // Index of the property with one of these names, or -1
    int find(std::initializer_list<const char*> names) const {
        for (size_t i = 0; i < properties.size(); ++i)
            for (const char* candidate : names)
                if (properties[i].name == candidate)
                    return (int)i;
        return -1;
    }
};

struct PlyHeader {
    bool                    ascii = true;
    std::vector<PlyElement> elements;
};

PlyType parseType(std::string_view name) {
    if (name == "char"   || name == "int8")    return PlyType::Int8;
    if (name == "uchar"  || name == "uint8")   return PlyType::UInt8;
    if (name == "short"  || name == "int16")   return PlyType::Int16;
    if (name == "ushort" || name == "uint16")  return PlyType::UInt16;
    if (name == "int"    || name == "int32")   return PlyType::Int32;
    if (name == "uint"   || name == "uint32")  return PlyType::UInt32;
    if (name == "float"  || name == "float32") return PlyType::Float32;
    if (name == "double" || name == "float64") return PlyType::Float64;
    throw std::runtime_error("Unknown PLY property type '" + std::string(name) + "'");
}

// "float x" or "list uchar int vertex_indices"
PlyProperty parseProperty(std::string_view line) {
    PlyProperty property;
    std::string_view type = nextWord(line);
    if (type == "list") {
        property.isList    = true;
        property.countType = parseType(nextWord(line));
        type = nextWord(line);
    }
    property.type = parseType(type);
    property.name = nextWord(line);
    return property;
}

// Leaves `text` at the first byte after the header
PlyHeader readHeader(std::string_view& text) {
    if (nextWord(text) != "ply")
        throw std::runtime_error("Not a PLY file");

    PlyHeader header;
    while (!text.empty()) {
        std::string_view line = nextLine(text);
        const std::string_view keyword = nextWord(line);

        if (keyword == "format") {
            const std::string_view format = nextWord(line);
            if (format != "ascii" && format != "binary_little_endian")
                throw std::runtime_error("Unsupported PLY format '" + std::string(format) + "'");
            header.ascii = format == "ascii";
        }
        else if (keyword == "element") {
            PlyElement element;
            element.name = nextWord(line);
            nextNumber(line, element.count);
            header.elements.push_back(element);
        }
        else if (keyword == "property") {
            if (header.elements.empty())
                throw std::runtime_error("PLY property before any element");
            header.elements.back().properties.push_back(parseProperty(line));
        }
        else if (keyword == "end_header") {
            break;
        }
    }
    return header;
}

class PlyReader {
public:
    PlyReader(std::string_view data, bool ascii) : m_data(data), m_ascii(ascii) {}

    // values gets the row's numbers by property index, list the items of property listIndex
    void readRow(const PlyElement& element, int listIndex, std::vector<double>& values, std::vector<int>& list) {
        values.resize(element.properties.size());
        list.clear();

        for (size_t i = 0; i < element.properties.size(); ++i) {
            const PlyProperty& property = element.properties[i];
            if (!property.isList) {
                values[i] = read(property.type);
                continue;
            }

            const int count = (int)read(property.countType);
            for (int j = 0; j < count; ++j) {
                const double item = read(property.type);
                if ((int)i == listIndex)
                    list.push_back((int)item);
            }
        }
    }

private:
    double read(PlyType type) {
        if (m_ascii)
            return readText();
        switch (type) {
            case PlyType::Int8:    return readBinary<int8_t>();
            case PlyType::UInt8:   return readBinary<uint8_t>();
            case PlyType::Int16:   return readBinary<int16_t>();
            case PlyType::UInt16:  return readBinary<uint16_t>();
            case PlyType::Int32:   return readBinary<int32_t>();
            case PlyType::UInt32:  return readBinary<uint32_t>();
            case PlyType::Float32: return readBinary<float>();
            default:               return readBinary<double>();
        }
    }

    double readText() {
        double value;
        if (!nextNumber(m_data, value))
            throw std::runtime_error("Unexpected end of PLY data");
        return value;
    }

    template <typename T>
    double readBinary() {
        if (m_data.size() < sizeof(T))
            throw std::runtime_error("Unexpected end of PLY data");
        T value;
        std::memcpy(&value, m_data.data(), sizeof(T));
        m_data.remove_prefix(sizeof(T));
        return (double)value;
    }

    std::string_view m_data;
    bool             m_ascii;
};

void readVertices(PlyReader& reader, const PlyElement& element, OBJMesh& mesh) {
    const int x  = element.find({ "x" });
    const int y  = element.find({ "y" });
    const int z  = element.find({ "z" });
    const int nx = element.find({ "nx" });
    const int ny = element.find({ "ny" });
    const int nz = element.find({ "nz" });
    const int u  = element.find({ "u", "s", "texture_u", "texture_s" });
    const int v  = element.find({ "v", "t", "texture_v", "texture_t" });

    if (x < 0 || y < 0 || z < 0)
        throw std::runtime_error("PLY vertex has no x, y, z");
    const bool hasNormals   = nx >= 0 && ny >= 0 && nz >= 0;
    const bool hasTexcoords = u >= 0 && v >= 0;

    mesh.positions.reserve(element.count);
    if (hasNormals)
        mesh.normals.reserve(element.count);
    if (hasTexcoords)
        mesh.texcoords.reserve(element.count);

    std::vector<double> row;
    std::vector<int>    unusedList;
    for (size_t i = 0; i < element.count; ++i) {
        reader.readRow(element, -1, row, unusedList);
        mesh.positions.push_back(Point3f((float)row[x], (float)row[y], (float)row[z]));
        if (hasNormals)
            mesh.normals.push_back(Vector3f((float)row[nx], (float)row[ny], (float)row[nz]));
        if (hasTexcoords)
            mesh.texcoords.push_back(Point2f((float)row[u], (float)row[v]));
    }
}

void readFaces(PlyReader& reader, const PlyElement& element, OBJMesh& mesh) {
    const int indices = element.find({ "vertex_indices", "vertex_index" });
    mesh.vertexIndex.reserve(3 * element.count);

    std::vector<double> row;
    std::vector<int>    corners;
    for (size_t i = 0; i < element.count; ++i) {
        reader.readRow(element, indices, row, corners);

        // Split the polygon into a fan of triangles around its first corner
        for (size_t c = 2; c < corners.size(); ++c) {
            mesh.vertexIndex.push_back(corners[0]);
            mesh.vertexIndex.push_back(corners[c - 1]);
            mesh.vertexIndex.push_back(corners[c]);
        }
    }
}

void skipElement(PlyReader& reader, const PlyElement& element) {
    std::vector<double> row;
    std::vector<int>    unusedList;
    for (size_t i = 0; i < element.count; ++i)
        reader.readRow(element, -1, row, unusedList);
}

// Each vertex gets the average normal of its faces, weighted by their area
void computeNormals(OBJMesh& mesh) {
    mesh.normals.assign(mesh.positions.size(), Vector3f(0.f));

    for (size_t i = 0; i < mesh.vertexIndex.size(); i += 3) {
        const int a = mesh.vertexIndex[i];
        const int b = mesh.vertexIndex[i + 1];
        const int c = mesh.vertexIndex[i + 2];
        const Vector3f faceNormal = cross(mesh.positions[b] - mesh.positions[a], mesh.positions[c] - mesh.positions[a]);
        mesh.normals[a] += faceNormal;
        mesh.normals[b] += faceNormal;
        mesh.normals[c] += faceNormal;
    }

    for (Vector3f& n : mesh.normals)
        n = n.lengthSquared() > 0.f ? n / n.length() : Vector3f(0.f, 0.f, 1.f);
}

} // namespace

OBJMesh loadPLY(const std::string& path) {
    const std::string file = readFile(path);
    std::string_view text = file;

    const PlyHeader header = readHeader(text);
    PlyReader reader(text, header.ascii);

    OBJMesh mesh;
    for (const PlyElement& element : header.elements) {
        if (element.name == "vertex")
            readVertices(reader, element, mesh);
        else if (element.name == "face")
            readFaces(reader, element, mesh);
        else
            skipElement(reader, element);
    }

    if (mesh.positions.empty())
        throw std::runtime_error("PLY file has no vertices");
    for (int index : mesh.vertexIndex)
        if (index < 0 || index >= (int)mesh.positions.size())
            throw std::runtime_error("PLY face index out of range: " + std::to_string(index));

    if (mesh.normals.empty())
        computeNormals(mesh);

    // Normals and texcoords are stored per vertex
    mesh.normalIndex = mesh.vertexIndex;
    if (mesh.texcoords.empty())
        mesh.texcoordIndex.assign(mesh.vertexIndex.size(), -1);
    else
        mesh.texcoordIndex = mesh.vertexIndex;
    return mesh;
}

} // namespace futaba
