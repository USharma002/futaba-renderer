#include "obj_loader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace futaba {

// v, v/vt, v//vn or v/vt/vn; negative indices count back from the end
static void parseCorner(const std::string& token, int numVerts, int numTexcoords, int numNormals,
                        int& v, int& t, int& n)
{
    auto index = [](const std::string& s, int count) {
        int i = std::stoi(s);
        if (i < 0) i += count + 1;
        return i - 1;
    };

    const size_t s1 = token.find('/');
    v = index(token.substr(0, s1), numVerts);

    t = -1;
    n = -1;
    if (s1 != std::string::npos) {
        const size_t s2 = token.find('/', s1 + 1);
        const std::string ts = token.substr(s1 + 1, s2 == std::string::npos ? std::string::npos : s2 - s1 - 1);
        if (!ts.empty())
            t = index(ts, numTexcoords);
        if (s2 != std::string::npos && s2 + 1 < token.size())
            n = index(token.substr(s2 + 1), numNormals);
    }

    if (v < 0 || v >= numVerts)
        throw std::runtime_error("OBJ vertex index out of range: '" + token + "'");
    if (t >= numTexcoords)
        throw std::runtime_error("OBJ texcoord index out of range: '" + token + "'");
    if (n >= numNormals)
        throw std::runtime_error("OBJ normal index out of range: '" + token + "'");
}

OBJMesh loadOBJ(const std::string& path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Cannot open OBJ file: " + path);

    OBJMesh mesh;
    std::vector<int> faceV, faceT, faceN;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string token;
        ss >> token;

        if (token == "v") {
            Point3f p;
            ss >> p.x >> p.y >> p.z;
            mesh.positions.push_back(p);
        }
        else if (token == "vt") {
            Point2f t(0.f);
            ss >> t.x >> t.y;
            t.y = 1.f - t.y;   // Mitsuba flips OBJ v so that v = 0 is the image's top row
            mesh.texcoords.push_back(t);
        }
        else if (token == "vn") {
            Vector3f n;
            ss >> n.x >> n.y >> n.z;
            mesh.normals.push_back(n);
        }
        else if (token == "f") {
            faceV.clear();
            faceT.clear();
            faceN.clear();
            std::string corner;
            while (ss >> corner) {
                int v, t, n;
                parseCorner(corner, (int)mesh.positions.size(), (int)mesh.texcoords.size(),
                            (int)mesh.normals.size(), v, t, n);
                faceV.push_back(v);
                faceT.push_back(t);
                faceN.push_back(n);
            }

            for (size_t i = 1; i + 1 < faceV.size(); ++i) {
                for (size_t c : { size_t(0), i, i + 1 }) {
                    mesh.vertexIndex.push_back(faceV[c]);
                    mesh.texcoordIndex.push_back(faceT[c]);
                    mesh.normalIndex.push_back(faceN[c]);
                }
            }
        }
    }

    if (mesh.positions.empty())
        throw std::runtime_error("OBJ file has no vertices: " + path);
    return mesh;
}

} // namespace futaba
