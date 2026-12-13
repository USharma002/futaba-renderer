#pragma once

#include <cstdint>
#include "types.cuh"

// BSDFSample is the primary in/out record for BSDF sampling.

namespace futaba {

// Lobe flags, as in pbrt-v4
enum BxDFFlag : uint8_t {
    BXDF_UNSET        = 0,
    BXDF_REFLECTION   = 1 << 0,
    BXDF_TRANSMISSION = 1 << 1,
    BXDF_DIFFUSE      = 1 << 2,
    BXDF_GLOSSY       = 1 << 3,
    BXDF_SPECULAR     = 1 << 4,

    BXDF_DIFFUSE_REFLECTION    = BXDF_DIFFUSE  | BXDF_REFLECTION,
    BXDF_DIFFUSE_TRANSMISSION  = BXDF_DIFFUSE  | BXDF_TRANSMISSION,
    BXDF_GLOSSY_REFLECTION     = BXDF_GLOSSY   | BXDF_REFLECTION,
    BXDF_GLOSSY_TRANSMISSION   = BXDF_GLOSSY   | BXDF_TRANSMISSION,
    BXDF_SPECULAR_REFLECTION   = BXDF_SPECULAR | BXDF_REFLECTION,
    BXDF_SPECULAR_TRANSMISSION = BXDF_SPECULAR | BXDF_TRANSMISSION,
};

struct BxDFFlags {
    uint8_t bits;

    HD BxDFFlags(int b = BXDF_UNSET) : bits((uint8_t)b) {}

    HD bool isReflective() const   { return bits & BXDF_REFLECTION; }
    HD bool isTransmissive() const { return bits & BXDF_TRANSMISSION; }
    HD bool isDiffuse() const      { return bits & BXDF_DIFFUSE; }
    HD bool isGlossy() const       { return bits & BXDF_GLOSSY; }
    HD bool isSpecular() const     { return bits & BXDF_SPECULAR; }
    HD bool isNonSpecular() const  { return bits & (BXDF_DIFFUSE | BXDF_GLOSSY); }
};

struct BSDFSample {
    Vector3f wi;           // Sampled incident direction (local frame in the models, world from BSDF::sample)
    float    pdf;          // Solid-angle PDF of wi
    float    eta;          // IOR ratio etaI/etaT; 1 for non-transmissive events
    Color3f  value;        // BSDF value f(wo, wi), without the cosine
    BxDFFlags flags;       // lobe that was sampled

    HD BSDFSample()
        : wi(0.f), pdf(0.f),
          eta(1.f), value(0.f) {}

    HD bool is_valid() const { return pdf > 0.f; }
    HD bool isReflection() const   { return flags.isReflective(); }
    HD bool isTransmission() const { return flags.isTransmissive(); }
    HD bool isSpecular() const     { return flags.isSpecular(); }
};

} // namespace futaba