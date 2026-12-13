#pragma once

#include <vector_functions.h>
#include "common.cuh"

namespace futaba {

enum class TonemapType : int {
    None     = 0,
    Reinhard = 1,
    ACES     = 2,
    Filmic   = 3,
};

HD Color3f tonemapReinhard(const Color3f& c) {
    return c / (1 + c);
}

HD float acesChannel(float x) {
    const float a = 2.51f, b = 0.03f, c = 2.43f, d = 0.59f, e = 0.14f;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.f, 1.f);
}

HD Color3f tonemapACES(const Color3f& c) {
    return Color3f(acesChannel(c.x), acesChannel(c.y), acesChannel(c.z));
}

HD float filmicChannel(float x) {
    const float A = 0.15f, B = 0.50f, C = 0.10f, D = 0.20f, E = 0.02f, F = 0.30f;
    return (x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F) - E / F;
}

// Uncharted 2 (Hable), exposure bias 2, white point 11.2
HD Color3f tonemapFilmic(const Color3f& c) {
    const float exposureBias = 2.f;
    const float whiteScale   = 1.f / filmicChannel(11.2f);
    return Color3f(filmicChannel(exposureBias * c.x), filmicChannel(exposureBias * c.y),
                   filmicChannel(exposureBias * c.z)) * whiteScale;
}

HD Color3f tonemap(const Color3f& c, TonemapType type) {
    switch (type) {
        case TonemapType::Reinhard: return tonemapReinhard(c);
        case TonemapType::ACES:     return tonemapACES(c);
        case TonemapType::Filmic:   return tonemapFilmic(c);
        case TonemapType::None:
        default:                    return c;
    }
}

HD uchar4 toDisplayPixel(const Color3f& linear, TonemapType type) {
    const Color3f c = toSRGB(tonemap(linear, type));
    return make_uchar4((unsigned char)clamp(c.x * 255.f, 0.f, 255.f),
                       (unsigned char)clamp(c.y * 255.f, 0.f, 255.f),
                       (unsigned char)clamp(c.z * 255.f, 0.f, 255.f),
                       255);
}

} // namespace futaba
