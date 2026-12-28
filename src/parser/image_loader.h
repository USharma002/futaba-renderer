#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "texture.cuh"

namespace futaba {

// One word per pixel, row 0 at the top
struct Image {
    int                   width  = 0;
    int                   height = 0;
    TexelFormat           format = TexelFormat::SRGB8;
    std::vector<uint32_t> texels;
};

// PNG, JPG, BMP and TGA as SRGB8, HDR and EXR as RGB9E5. Throws on failure.
Image loadImage(const std::string& path);

} // namespace futaba
