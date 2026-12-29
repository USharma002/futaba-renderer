#include "image_loader.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <stb_image.h>
#include <tinyexr.h>

namespace futaba {

// Shared-exponent encoding of GL_EXT_texture_shared_exponent
uint32_t encodeRGB9E5(float r, float g, float b) {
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

// Keeps the first three of each pixel's channels
static std::vector<uint32_t> packHDR(const float* data, size_t pixelCount, int channels) {
    std::vector<uint32_t> texels(pixelCount);
    for (size_t i = 0; i < pixelCount; ++i) {
        const float* pixel = data + i * channels;
        texels[i] = encodeRGB9E5(pixel[0], pixel[1], pixel[2]);
    }
    return texels;
}

static std::vector<uint32_t> packRGB8(const unsigned char* data, size_t pixelCount) {
    std::vector<uint32_t> texels(pixelCount);
    for (size_t i = 0; i < pixelCount; ++i) {
        const unsigned char* pixel = data + i * 3;
        texels[i] = (uint32_t)pixel[0] | ((uint32_t)pixel[1] << 8) | ((uint32_t)pixel[2] << 16);
    }
    return texels;
}

static Image loadEXR(const std::string& path) {
    Image image;
    image.format = TexelFormat::RGB9E5;

    float* data = nullptr;
    const char* error = nullptr;
    if (LoadEXR(&data, &image.width, &image.height, path.c_str(), &error) != TINYEXR_SUCCESS) {
        const std::string message = error ? error : "unknown error";
        FreeEXRErrorMessage(error);
        throw std::runtime_error("Cannot load EXR '" + path + "': " + message);
    }
    image.texels = packHDR(data, (size_t)image.width * image.height, 4);
    free(data);
    return image;
}

static Image loadHDR(const std::string& path) {
    Image image;
    image.format = TexelFormat::RGB9E5;

    float* data = stbi_loadf(path.c_str(), &image.width, &image.height, nullptr, 3);
    if (!data)
        throw std::runtime_error("Cannot load image '" + path + "': " + stbi_failure_reason());
    image.texels = packHDR(data, (size_t)image.width * image.height, 3);
    stbi_image_free(data);
    return image;
}

static Image loadRGB8(const std::string& path) {
    Image image;
    image.format = TexelFormat::SRGB8;

    unsigned char* data = stbi_load(path.c_str(), &image.width, &image.height, nullptr, 3);
    if (!data)
        throw std::runtime_error("Cannot load image '" + path + "': " + stbi_failure_reason());
    image.texels = packRGB8(data, (size_t)image.width * image.height);
    stbi_image_free(data);
    return image;
}

Image loadImage(const std::string& path) {
    std::string extension = path.substr(path.find_last_of('.') + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return (char)std::tolower(c); });

    if (extension == "exr")
        return loadEXR(path);
    if (extension == "hdr")
        return loadHDR(path);
    return loadRGB8(path);
}

Image loadImageFromMemory(const std::vector<unsigned char>& file) {
    Image image;
    image.format = TexelFormat::SRGB8;

    unsigned char* data = stbi_load_from_memory(file.data(), (int)file.size(), &image.width, &image.height, nullptr, 4);
    if (!data)
        throw std::runtime_error(std::string("Cannot decode an image: ") + stbi_failure_reason());

    image.texels.resize((size_t)image.width * image.height);
    std::memcpy(image.texels.data(), data, image.texels.size() * sizeof(uint32_t));
    stbi_image_free(data);
    return image;
}

Color3f meanColor(const Image& image) {
    double sum[3] = { 0.0, 0.0, 0.0 };
    for (uint32_t texel : image.texels) {
        const Color3f color = decodeTexel(texel, image.format);
        sum[0] += color.x;
        sum[1] += color.y;
        sum[2] += color.z;
    }
    const double n = (double)std::max<size_t>(image.texels.size(), 1);
    return Color3f((float)(sum[0] / n), (float)(sum[1] / n), (float)(sum[2] / n));
}

} // namespace futaba
