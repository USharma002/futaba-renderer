#pragma once

#include <string>
#include <vector>
#include "types.cuh"

namespace futaba {

struct OBJMesh {
    std::vector<Point3f>  positions;
    std::vector<Vector3f> normals;
    std::vector<Point2f>  texcoords;
    std::vector<int>      vertexIndex;
    std::vector<int>      normalIndex;
    std::vector<int>      texcoordIndex;   // -1 where a corner has no UV

    size_t triangleCount() const { return vertexIndex.size() / 3; }
};

OBJMesh loadOBJ(const std::string& path);

} // namespace futaba
