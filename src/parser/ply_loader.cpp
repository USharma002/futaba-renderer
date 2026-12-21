#include "ply_loader.h"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace futaba {

namespace {

enum class PlyType { Int8, UInt8, Int16, UInt16, Int32, UInt32, Float32, Float64 };

struct PlyProperty {
    std::string name;
    bool        isList = false;
    PlyType     countType = PlyType::UInt8;
    PlyType     type      = PlyType::Float32;
};

struct PlyElement {
    std::string              name;
    size_t                   count = 0;
    std::vector<PlyProperty> props;
};

PlyType parseType(const std::string& s) {
    if (s == "char"   || s == "int8")    return PlyType::Int8;
    if (s == "uchar"  || s == "uint8")   return PlyType::UInt8;
    if (s == "short"  || s == "int16")   return PlyType::Int16;
    if (s == "ushort" || s == "uint16")  return PlyType::UInt16;
    if (s == "int"    || s == "int32")   return PlyType::Int32;
    if (s == "uint"   || s == "uint32")  return PlyType::UInt32;
    if (s == "float"  || s == "float32") return PlyType::Float32;
    if (s == "double" || s == "float64") return PlyType::Float64;
    throw std::runtime_error("Unknown PLY property type '" + s + "'");
}

template <typename T>
double readAs(const std::vector<char>& data, size_t& cursor) {
    if (cursor + sizeof(T) > data.size())
        throw std::runtime_error("Unexpected end of PLY data");
    T v;
    std::memcpy(&v, data.data() + cursor, sizeof(T));
    cursor += sizeof(T);
    return (double)v;
}

double readBinary(const std::vector<char>& data, size_t& cursor, PlyType t) {
    switch (t) {
        case PlyType::Int8:    return readAs<int8_t>(data, cursor);
        case PlyType::UInt8:   return readAs<uint8_t>(data, cursor);
        case PlyType::Int16:   return readAs<int16_t>(data, cursor);
        case PlyType::UInt16:  return readAs<uint16_t>(data, cursor);
        case PlyType::Int32:   return readAs<int32_t>(data, cursor);
        case PlyType::UInt32:  return readAs<uint32_t>(data, cursor);
        case PlyType::Float32: return readAs<float>(data, cursor);
        default:               return readAs<double>(data, cursor);
    }
}

double readAscii(std::istream& in) {
    double v;
    if (!(in >> v))
        throw std::runtime_error("Unexpected end of PLY data");
    return v;
}

} // namespace

OBJMesh loadPLY(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open PLY file: " + path);

    std::string line;
    std::getline(file, line);
    if (line.rfind("ply", 0) != 0)
        throw std::runtime_error("Not a PLY file: " + path);

    bool binary = false;
    std::vector<PlyElement> elements;

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::istringstream ss(line);
        std::string word;
        ss >> word;

        if (word == "format") {
            std::string fmt;
            ss >> fmt;
            if (fmt == "binary_little_endian")
                binary = true;
            else if (fmt != "ascii")
                throw std::runtime_error("Unsupported PLY format '" + fmt + "': " + path);
        }
        else if (word == "element") {
            PlyElement e;
            ss >> e.name >> e.count;
            elements.push_back(e);
        }
        else if (word == "property") {
            if (elements.empty())
                throw std::runtime_error("PLY property before any element: " + path);
            PlyProperty p;
            std::string t;
            ss >> t;
            if (t == "list") {
                std::string ct, it;
                ss >> ct >> it;
                p.isList    = true;
                p.countType = parseType(ct);
                p.type      = parseType(it);
            } else {
                p.type = parseType(t);
            }
            ss >> p.name;
            elements.back().props.push_back(p);
        }
        else if (word == "end_header") {
            break;
        }
    }

    std::vector<char> data;
    size_t cursor = 0;
    if (binary) {
        const std::streampos dataStart = file.tellg();
        file.seekg(0, std::ios::end);
        data.resize((size_t)(file.tellg() - dataStart));
        file.seekg(dataStart);
        file.read(data.data(), (std::streamsize)data.size());
    }

    OBJMesh mesh;
    std::vector<double> values;
    std::vector<int>    face;
    for (const PlyElement& e : elements) {
        if (e.name == "vertex") {
            mesh.positions.reserve(e.count);
            mesh.normals.reserve(e.count);
            mesh.texcoords.reserve(e.count);
        } else if (e.name == "face") {
            mesh.vertexIndex.reserve(3 * e.count);
            mesh.normalIndex.reserve(3 * e.count);
            mesh.texcoordIndex.reserve(3 * e.count);
        }
    }

    for (const PlyElement& e : elements) {
        int ix = -1, iy = -1, iz = -1, inx = -1, iny = -1, inz = -1, iu = -1, iv = -1, iface = -1;
        for (int i = 0; i < (int)e.props.size(); ++i) {
            const std::string& n = e.props[i].name;
            if      (n == "x")  ix  = i;
            else if (n == "y")  iy  = i;
            else if (n == "z")  iz  = i;
            else if (n == "nx") inx = i;
            else if (n == "ny") iny = i;
            else if (n == "nz") inz = i;
            else if (n == "u" || n == "s" || n == "texture_u" || n == "texture_s") iu = i;
            else if (n == "v" || n == "t" || n == "texture_v" || n == "texture_t") iv = i;
            else if (e.props[i].isList && (n == "vertex_indices" || n == "vertex_index")) iface = i;
        }

        const bool isVertex = e.name == "vertex";
        const bool isFace   = e.name == "face";
        const bool hasNormals = isVertex && inx >= 0 && iny >= 0 && inz >= 0;
        const bool hasUVs     = isVertex && iu >= 0 && iv >= 0;
        values.resize(e.props.size());

        for (size_t k = 0; k < e.count; ++k) {
            for (int i = 0; i < (int)e.props.size(); ++i) {
                const PlyProperty& p = e.props[i];
                if (!p.isList) {
                    values[i] = binary ? readBinary(data, cursor, p.type) : readAscii(file);
                    continue;
                }
                const int n = (int)(binary ? readBinary(data, cursor, p.countType) : readAscii(file));
                face.clear();
                for (int j = 0; j < n; ++j)
                    face.push_back((int)(binary ? readBinary(data, cursor, p.type) : readAscii(file)));

                if (isFace && i == iface) {
                    for (int j = 1; j + 1 < n; ++j) {
                        for (int c : { 0, j, j + 1 }) {
                            mesh.vertexIndex.push_back(face[c]);
                            mesh.normalIndex.push_back(-1);
                            mesh.texcoordIndex.push_back(-1);
                        }
                    }
                }
            }
            if (!binary && !file)
                throw std::runtime_error("Unexpected end of PLY data: " + path);

            if (isVertex) {
                if (ix < 0 || iy < 0 || iz < 0)
                    throw std::runtime_error("PLY vertex has no x/y/z: " + path);
                mesh.positions.push_back(Point3f((float)values[ix], (float)values[iy], (float)values[iz]));
                if (hasNormals)
                    mesh.normals.push_back(Vector3f((float)values[inx], (float)values[iny], (float)values[inz]));
                if (hasUVs)
                    mesh.texcoords.push_back(Point2f((float)values[iu], (float)values[iv]));
            }
        }
    }

    if (mesh.positions.empty())
        throw std::runtime_error("PLY file has no vertices: " + path);

    const int numVerts = (int)mesh.positions.size();
    if (mesh.normals.empty()) {
        mesh.normals.assign(numVerts, Vector3f(0.f));
        for (size_t i = 0; i + 2 < mesh.vertexIndex.size(); i += 3) {
            const int a = mesh.vertexIndex[i], b = mesh.vertexIndex[i + 1], c = mesh.vertexIndex[i + 2];
            if (a < 0 || b < 0 || c < 0 || a >= numVerts || b >= numVerts || c >= numVerts) continue;
            const Vector3f fn = cross(mesh.positions[b] - mesh.positions[a], mesh.positions[c] - mesh.positions[a]);
            mesh.normals[a] += fn;
            mesh.normals[b] += fn;
            mesh.normals[c] += fn;
        }
        for (Vector3f& n : mesh.normals)
            n = n.lengthSquared() > 0.f ? n / n.length() : Vector3f(0.f, 0.f, 1.f);
    }
    const bool perVertexNormals = mesh.normals.size() == mesh.positions.size();
    const bool perVertexUVs     = mesh.texcoords.size() == mesh.positions.size();
    for (size_t i = 0; i < mesh.vertexIndex.size(); ++i) {
        if (mesh.vertexIndex[i] < 0 || mesh.vertexIndex[i] >= numVerts)
            throw std::runtime_error("PLY face index out of range: " + path);
        if (perVertexNormals)
            mesh.normalIndex[i] = mesh.vertexIndex[i];
        if (perVertexUVs)
            mesh.texcoordIndex[i] = mesh.vertexIndex[i];
    }
    return mesh;
}

} // namespace futaba
