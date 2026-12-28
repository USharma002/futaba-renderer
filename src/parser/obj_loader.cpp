#include "obj_loader.h"
#include "text_reader.h"

namespace futaba {

namespace {

// Indices into OBJMesh, or -1 where the file gives none
struct FaceCorner {
    int position;
    int texcoord;
    int normal;
};

// OBJ indices count from 1, or back from the latest element if negative
int parseIndex(std::string_view text, size_t count) {
    int index;
    if (!nextNumber(text, index))
        return -1;
    if (index < 0)
        index += (int)count + 1;
    if (index > (int)count)
        throw std::runtime_error("OBJ face index out of range: " + std::to_string(index));
    return index - 1;
}

// v, v/vt, v//vn or v/vt/vn
FaceCorner parseCorner(std::string_view word, const OBJMesh& mesh) {
    FaceCorner corner;
    corner.position = parseIndex(nextField(word, '/'), mesh.positions.size());
    corner.texcoord = parseIndex(nextField(word, '/'), mesh.texcoords.size());
    corner.normal   = parseIndex(nextField(word, '/'), mesh.normals.size());

    if (corner.position < 0)
        throw std::runtime_error("OBJ face corner has no valid vertex index");
    return corner;
}

void addCorner(OBJMesh& mesh, const FaceCorner& corner) {
    mesh.vertexIndex.push_back(corner.position);
    mesh.texcoordIndex.push_back(corner.texcoord);
    mesh.normalIndex.push_back(corner.normal);
}

} // namespace

OBJMesh loadOBJ(const std::string& path) {
    const std::string file = readFile(path);
    std::string_view text = file;

    OBJMesh mesh;
    std::vector<FaceCorner> corners;

    while (!text.empty()) {
        std::string_view line = nextLine(text);
        const std::string_view keyword = nextWord(line);

        if (keyword == "v") {
            Point3f position;
            nextNumber(line, position.x);
            nextNumber(line, position.y);
            nextNumber(line, position.z);
            mesh.positions.push_back(position);
        }
        else if (keyword == "vt") {
            Point2f texcoord;
            nextNumber(line, texcoord.x);
            nextNumber(line, texcoord.y);
            texcoord.y = 1.f - texcoord.y;   // Mitsuba flips OBJ v so that v = 0 is the image's top row
            mesh.texcoords.push_back(texcoord);
        }
        else if (keyword == "vn") {
            Vector3f normal;
            nextNumber(line, normal.x);
            nextNumber(line, normal.y);
            nextNumber(line, normal.z);
            mesh.normals.push_back(normal);
        }
        else if (keyword == "f") {
            corners.clear();
            for (std::string_view word = nextWord(line); !word.empty(); word = nextWord(line))
                corners.push_back(parseCorner(word, mesh));

            // Split the polygon into a fan of triangles around its first corner
            for (size_t i = 2; i < corners.size(); ++i) {
                addCorner(mesh, corners[0]);
                addCorner(mesh, corners[i - 1]);
                addCorner(mesh, corners[i]);
            }
        }
    }

    if (mesh.positions.empty())
        throw std::runtime_error("OBJ file has no vertices");
    return mesh;
}

} // namespace futaba
