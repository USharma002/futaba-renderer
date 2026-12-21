#pragma once

#include <cstdint>
#include "types.cuh"

namespace futaba {

enum class TextureType : uint32_t {
    Bitmap       = 0,
    Checkerboard = 1,
};

// Every texel is one 32-bit word
enum class TexelFormat : uint32_t {
    SRGB8   = 0,   // 8-bit RGB, sRGB encoded (colour images)
    Linear8 = 1,   // 8-bit RGB, stored as is (raw: normal and bump maps)
    RGB9E5  = 2,   // HDR: 9-bit mantissas with a shared 5-bit exponent (EXR, HDR)
};

enum class WrapMode : uint32_t {
    Repeat = 0,
    Mirror = 1,
    Clamp  = 2,
};

// Bitmap pixels live in one shared array (Scene::texels) with row 0 at the top
// of the image. uv (0, 0) is the top-left corner, as in Mitsuba.
struct Texture {
    TextureType type     = TextureType::Bitmap;
    TexelFormat format   = TexelFormat::SRGB8;
    WrapMode    wrap     = WrapMode::Repeat;
    bool        bilinear = true;

    uint32_t offset = 0;      // first texel in Scene::texels
    int      width  = 0;
    int      height = 0;

    // uv' = [uvScale.x uvCross.x; uvCross.y uvScale.y] * uv + uvOffset
    Point2f  uvScale  = Point2f(1.f, 1.f);
    Point2f  uvCross  = Point2f(0.f, 0.f);
    Point2f  uvOffset = Point2f(0.f, 0.f);

    // Checkerboard colours
    Color3f  color0 = Color3f(0.4f);
    Color3f  color1 = Color3f(0.2f);

    Color3f  mean = Color3f(0.f);   // average colour, filled by the loader
};

// sRGB-encoded value in [0, 1] to linear
HD float srgbToLinear(float c) {
    return c <= 0.04045f ? c * (1.f / 12.92f) : powf((c + 0.055f) * (1.f / 1.055f), 2.4f);
}

// One stored 32-bit texel to a linear colour
HD Color3f decodeTexel(uint32_t word, TexelFormat format) {
    // Bits 0-26: three 9-bit mantissas (r, g, b); bits 27-31: the shared exponent
    if (format == TexelFormat::RGB9E5) {
        const float scale = ldexpf(1.f, (int)(word >> 27) - 24);   // 2^(exponent - 15 bias - 9 bits)
        return Color3f((float)(word & 511u)         * scale,
                       (float)((word >> 9)  & 511u) * scale,
                       (float)((word >> 18) & 511u) * scale);
    }

    // Bits 0-23: r, g, b as bytes
    const Color3f c((float)(word & 255u)         * (1.f / 255.f),
                    (float)((word >> 8)  & 255u) * (1.f / 255.f),
                    (float)((word >> 16) & 255u) * (1.f / 255.f));

    if (format == TexelFormat::Linear8)
        return c;
    return Color3f(srgbToLinear(c.x), srgbToLinear(c.y), srgbToLinear(c.z));
}

// A texel index outside [0, size) moved back inside by the wrap mode
HD int wrapTexel(int index, int size, WrapMode mode) {
    switch (mode) {
        case WrapMode::Clamp:
            return index < 0 ? 0 : (index >= size ? size - 1 : index);

        // Repeats forwards then backwards: 0 1 2 2 1 0 0 1 2 ...
        case WrapMode::Mirror: {
            int wrapped = index % (2 * size);
            if (wrapped < 0) wrapped += 2 * size;
            return wrapped < size ? wrapped : 2 * size - 1 - wrapped;
        }

        // Repeat; % can be negative in C++, so shift it back into range
        default: {
            const int wrapped = index % size;
            return wrapped < 0 ? wrapped + size : wrapped;
        }
    }
}

// The decoded texel at integer coordinates (x, y), wrapped into the image
HD Color3f texelAt(const Texture& t, const uint32_t* texels, int x, int y) {
    x = wrapTexel(x, t.width, t.wrap);
    y = wrapTexel(y, t.height, t.wrap);
    return decodeTexel(texels[t.offset + (uint32_t)y * (uint32_t)t.width + (uint32_t)x],
                       t.format);
}

// The texture's colour at uv
HD Color3f evalTexture(const Texture& t, const uint32_t* texels, const Point2f& uvIn) {
    const Point2f uv(uvIn.x * t.uvScale.x + uvIn.y * t.uvCross.x + t.uvOffset.x,
                     uvIn.x * t.uvCross.y + uvIn.y * t.uvScale.y + t.uvOffset.y);

    // 2 x 2 squares per unit of uv
    if (t.type == TextureType::Checkerboard) {
        const int cellX = (int)floorf(uv.x * 2.f);
        const int cellY = (int)floorf(uv.y * 2.f);
        return ((cellX + cellY) & 1) ? t.color1 : t.color0;
    }

    // Position in texels
    const float x = uv.x * t.width;
    const float y = uv.y * t.height;

    // Nearest: the texel that contains the position
    if (!t.bilinear)
        return texelAt(t, texels, (int)floorf(x), (int)floorf(y));

    // Bilinear: blend the four texels whose centres surround the position.
    // Texel centres are at +0.5, so shift by 0.5 before taking the first of the four (x0, y0).
    const float fx = x - 0.5f;
    const float fy = y - 0.5f;
    const int   x0 = (int)floorf(fx);
    const int   y0 = (int)floorf(fy);
    const float dx = fx - x0;   // weight towards x0 + 1
    const float dy = fy - y0;   // weight towards y0 + 1

    return texelAt(t, texels, x0,     y0)     * ((1.f - dx) * (1.f - dy))
         + texelAt(t, texels, x0 + 1, y0)     * (dx * (1.f - dy))
         + texelAt(t, texels, x0,     y0 + 1) * ((1.f - dx) * dy)
         + texelAt(t, texels, x0 + 1, y0 + 1) * (dx * dy);
}

} // namespace futaba
