#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "texture.cuh"

namespace futaba {

// PNG/JPG/BMP/TGA as 8-bit (SRGB8, or Linear8 if raw), HDR and EXR as RGB9E5.
// One word per pixel, row 0 at the top. Throws on failure.
void loadImage(const std::string& path, bool raw, int& width, int& height,
               std::vector<uint32_t>& texels, TexelFormat& format);

} // namespace futaba
