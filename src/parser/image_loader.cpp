#include "image_loader.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <stb_image.h>
#include <tinyexr.h>

namespace futaba {

// Shared-exponent encoding of GL_EXT_texture_shared_exponent
static uint32_t encodeRGB9E5(float r, float g, float b) {
    const float maxValue = 65408.f;
    auto clampc = [&](float c) { return std::isfinite(c) ? std::min(std::max(c, 0.f), maxValue) : 0.f; };
    r = clampc(r); g = clampc(g); b = clampc(b);

    const float maxc = std::max(r, std::max(g, b));
    int exp = std::max(-16, (int)std::floor(std::log2(std::max(maxc, 1e-30f)))) + 1 + 15;
    float denom = std::ldexp(1.f, exp - 15 - 9);
    if ((int)std::floor(maxc / denom + 0.5f) == 512) {
        denom *= 2.f;
        ++exp;
    }
    const uint32_t rm = (uint32_t)std::floor(r / denom + 0.5f);
    const uint32_t gm = (uint32_t)std::floor(g / denom + 0.5f);
    const uint32_t bm = (uint32_t)std::floor(b / denom + 0.5f);
    return rm | (gm << 9) | (bm << 18) | ((uint32_t)exp << 27);
}

void loadImage(const std::string& path, bool raw, int& width, int& height,
               std::vector<uint32_t>& texels, TexelFormat& format)
{
    std::string ext = path.substr(path.find_last_of('.') + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });

    if (ext == "exr") {
        float* rgba = nullptr;
        const char* err = nullptr;
        if (LoadEXR(&rgba, &width, &height, path.c_str(), &err) != TINYEXR_SUCCESS) {
            const std::string msg = err ? err : "unknown error";
            if (err) FreeEXRErrorMessage(err);
            throw std::runtime_error("Cannot load EXR '" + path + "': " + msg);
        }
        texels.resize((size_t)width * height);
        for (size_t i = 0; i < texels.size(); ++i)
            texels[i] = encodeRGB9E5(rgba[4 * i], rgba[4 * i + 1], rgba[4 * i + 2]);
        free(rgba);
        format = TexelFormat::RGB9E5;
        return;
    }

    int channels = 0;
    if (ext == "hdr") {
        float* data = stbi_loadf(path.c_str(), &width, &height, &channels, 3);
        if (!data)
            throw std::runtime_error("Cannot load image '" + path + "': " + stbi_failure_reason());
        texels.resize((size_t)width * height);
        for (size_t i = 0; i < texels.size(); ++i)
            texels[i] = encodeRGB9E5(data[3 * i], data[3 * i + 1], data[3 * i + 2]);
        stbi_image_free(data);
        format = TexelFormat::RGB9E5;
        return;
    }

    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 3);
    if (!data)
        throw std::runtime_error("Cannot load image '" + path + "': " + stbi_failure_reason());
    texels.resize((size_t)width * height);
    for (size_t i = 0; i < texels.size(); ++i)
        texels[i] = (uint32_t)data[3 * i] | ((uint32_t)data[3 * i + 1] << 8) | ((uint32_t)data[3 * i + 2] << 16);
    stbi_image_free(data);
    format = raw ? TexelFormat::Linear8 : TexelFormat::SRGB8;
}

} // namespace futaba
