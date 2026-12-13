#pragma once

#include <string>
#include "obj_loader.h"

namespace futaba {

/// Load an ASCII or binary little-endian PLY file (positions, optional normals, polygon faces)
OBJMesh loadPLY(const std::string& path);

} // namespace futaba
