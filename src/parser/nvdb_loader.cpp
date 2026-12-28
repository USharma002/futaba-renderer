#include "nvdb_loader.h"

#include <NanoVDB.h>
#include <stb_image.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <execution>
#include <fstream>
#include <numeric>
#include <stdexcept>

namespace futaba {

namespace {

// Layout from nanovdb/util/IO.h
struct FileHeader {
    char     magic[8];
    uint32_t version;
    uint16_t gridCount;
    uint16_t codec;
};

struct FileMetaData {
    uint64_t gridSize;
    uint64_t fileSize;
    uint64_t nameKey;
    uint64_t voxelCount;
    uint32_t gridType;
    uint32_t gridClass;
    double   worldBBox[6];
    int32_t  indexBBox[6];
    double   voxelSize[3];
    uint32_t nameSize;
    uint32_t nodeCount[4];
    uint32_t tileCount[3];
    uint16_t codec;
    uint16_t padding;
    uint32_t version;
};

enum Codec : uint16_t {
    CODEC_NONE  = 0,
    CODEC_ZIP   = 1,
    CODEC_BLOSC = 2,
};

struct alignas(NANOVDB_DATA_ALIGNMENT) GridBlock {
    uint8_t bytes[NANOVDB_DATA_ALIGNMENT];
};

Point3f indexToWorld(const nanovdb::FloatGrid& grid, double x, double y, double z) {
    const nanovdb::Vec3d p = grid.indexToWorld(nanovdb::Vec3d(x, y, z));
    return Point3f((float)p[0], (float)p[1], (float)p[2]);
}

bool seekGrid(std::ifstream& file, const std::string& path, const std::string& gridName, FileMetaData& found) {
    while (true) {
        FileHeader header;
        file.read((char*)&header, sizeof(header));
        if (!file)
            return false;
        if (std::memcmp(header.magic, "NanoVDB0", 8) != 0)
            throw std::runtime_error("'" + path + "' is not a NanoVDB file");

        std::vector<FileMetaData> metas(header.gridCount);
        std::vector<std::string>  names(header.gridCount);
        for (int i = 0; i < header.gridCount; ++i) {
            file.read((char*)&metas[i], sizeof(FileMetaData));
            std::vector<char> name(metas[i].nameSize);
            file.read(name.data(), metas[i].nameSize);
            names[i] = std::string(name.data());
        }

        for (int i = 0; i < header.gridCount; ++i) {
            if (names[i] == gridName) {
                found = metas[i];
                return true;
            }
            if (metas[i].codec == CODEC_NONE) {
                file.seekg(metas[i].gridSize, std::ios::cur);
            }
            else {
                int64_t compressedSize = 0;
                file.read((char*)&compressedSize, sizeof(compressedSize));
                file.seekg(compressedSize, std::ios::cur);
            }
        }
    }
}

} // namespace

DenseVolume loadNanoVDB(const std::string& path, const std::string& gridName) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open '" + path + "'");

    FileMetaData meta;
    if (!seekGrid(file, path, gridName, meta))
        throw std::runtime_error("'" + path + "' has no grid called '" + gridName + "'");

    std::vector<GridBlock> buffer(meta.gridSize / sizeof(GridBlock) + 1);
    char* gridBytes = (char*)buffer.data();

    if (meta.codec == CODEC_NONE) {
        file.read(gridBytes, meta.gridSize);
    }
    else if (meta.codec == CODEC_ZIP) {
        int64_t compressedSize = 0;
        file.read((char*)&compressedSize, sizeof(compressedSize));
        std::vector<char> compressed((size_t)compressedSize);
        file.read(compressed.data(), compressedSize);
        const int decodedSize = stbi_zlib_decode_buffer(gridBytes, (int)meta.gridSize, compressed.data(), (int)compressedSize);
        if (decodedSize != (int)meta.gridSize)
            throw std::runtime_error("'" + path + "' is damaged");
    }
    else {
        throw std::runtime_error("'" + path + "' uses Blosc compression, which is not supported");
    }
    if (!file)
        throw std::runtime_error("'" + path + "' is damaged");

    if (meta.gridType != (uint32_t)nanovdb::GridType::Float)
        throw std::runtime_error("'" + path + "' is not a float grid");
    const nanovdb::FloatGrid& grid = *reinterpret_cast<const nanovdb::FloatGrid*>(gridBytes);

    const nanovdb::CoordBBox box = grid.indexBBox();
    const nanovdb::Coord     low = box.min();
    const nanovdb::Coord     dim = box.dim();

    DenseVolume volume;
    volume.resolution = Vector3i(dim[0], dim[1], dim[2]);
    volume.values.resize((size_t)dim[0] * dim[1] * dim[2]);

    // ReadAccessor returns 0 for negative x indices with this NanoVDB header
    const nanovdb::FloatTree& tree = grid.tree();
    std::vector<int> slices(dim[2]);
    std::iota(slices.begin(), slices.end(), 0);
    std::for_each(std::execution::par, slices.begin(), slices.end(), [&](int z) {
        float* value = &volume.values[(size_t)z * dim[0] * dim[1]];
        for (int y = 0; y < dim[1]; ++y)
            for (int x = 0; x < dim[0]; ++x)
                *value++ = tree.getValue(nanovdb::Coord(low[0] + x, low[1] + y, low[2] + z));
    });

    const double ox = low[0] - 0.5, oy = low[1] - 0.5, oz = low[2] - 0.5;
    const Point3f  origin = indexToWorld(grid, ox, oy, oz);
    const Vector3f axisX  = indexToWorld(grid, ox + 1.0, oy, oz) - origin;
    const Vector3f axisY  = indexToWorld(grid, ox, oy + 1.0, oz) - origin;
    const Vector3f axisZ  = indexToWorld(grid, ox, oy, oz + 1.0) - origin;

    Matrix4f& m = volume.gridToWorld;
    m.m[0][0] = axisX.x; m.m[0][1] = axisY.x; m.m[0][2] = axisZ.x; m.m[0][3] = origin.x;
    m.m[1][0] = axisX.y; m.m[1][1] = axisY.y; m.m[1][2] = axisZ.y; m.m[1][3] = origin.y;
    m.m[2][0] = axisX.z; m.m[2][1] = axisY.z; m.m[2][2] = axisZ.z; m.m[2][3] = origin.z;
    return volume;
}

} // namespace futaba
