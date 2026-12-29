#pragma once

#include "types.cuh"

namespace futaba {

enum BSDFType {
    BSDF_ID_DIFFUSE          = 0,
    BSDF_ID_DIELECTRIC       = 1,
    BSDF_ID_MIRROR           = 2,
    BSDF_ID_CONDUCTOR        = 3,
    BSDF_ID_ROUGH_CONDUCTOR  = 4,
    BSDF_ID_PLASTIC          = 5,
    BSDF_ID_ROUGH_PLASTIC    = 6,
    BSDF_ID_ROUGH_DIELECTRIC = 7,
    BSDF_ID_THIN_DIELECTRIC  = 8,
    BSDF_ID_MICROFACET       = 9,
    BSDF_ID_NULL             = 10,  // invisible boundary (e.g. of a participating medium)
    BSDF_ID_DIFFUSE_TRANSMISSION = 11,
    BSDF_ID_PRINCIPLED       = 12,
};

enum MicrofacetType {
    MICROFACET_BECKMANN = 0,
    MICROFACET_GGX      = 1,
};

#define ROUGH_TRANSMITTANCE_RES 64

struct PrincipledParams {
    float metallic       = 0.f;
    float roughness      = 0.5f;
    float anisotropic    = 0.f;
    float specTint       = 0.f;
    float specTrans      = 0.f;
    float sheen          = 0.f;
    float sheenTint      = 0.5f;
    float flatness       = 0.f;
    float clearcoat      = 0.f;
    float clearcoatGloss = 0.f;
};

struct Material {
    BSDFType type = BSDF_ID_DIFFUSE;

    // Diffuse reflectance (diffuse, plastic, microfacet kd); tint for mirror and dielectric.
    // diffusetransmission: reflectance here, transmittance in specularTransmittance
    Color3f  albedo = Color3f(0.5f);

    // Scale on specular reflection / transmission (conductor, plastic, dielectric)
    Color3f  specularReflectance   = Color3f(1.f);
    Color3f  specularTransmittance = Color3f(1.f);

    // Interior / exterior index of refraction (dielectric, plastic)
    float    intIOR = 1.5f;
    float    extIOR = 1.000277f;

    // Complex index of refraction eta + i k (conductor). eta = 0, k = 1 is a perfect mirror.
    Color3f  eta = Color3f(0.f);
    Color3f  k   = Color3f(1.f);

    // Microfacet roughness (alpha), along the tangent and bitangent
    float    alphaU = 0.1f;
    float    alphaV = 0.1f;
    MicrofacetType distribution = MICROFACET_BECKMANN;

    // roughplastic: account for internal scattering darkening the diffuse layer
    bool     nonlinear = false;

    // roughplastic: transmittance of the rough coat over cos theta in [0, 1], and its internal reflectance
    float    roughTransmittance[ROUGH_TRANSMITTANCE_RES] = {};
    float    roughInternalReflectance = 0.f;

    // principled (Disney): base_color in albedo, eta in intIOR
    float    metallic       = 0.f;
    float    roughness      = 0.5f;
    float    anisotropic    = 0.f;
    float    specTint       = 0.f;
    float    specTrans      = 0.f;
    float    sheen          = 0.f;
    float    sheenTint      = 0.5f;
    float    flatness       = 0.f;
    float    clearcoat      = 0.f;
    float    clearcoatGloss = 0.f;

    // false: only the side the geometric normal points to reflects (Mitsuba's default)
    bool     twoSided = false;

    // Texture ids into Scene::textures, -1 if unused. albedo above holds the texture's mean.
    int      albedoTex   = -1;
    int      specularTex = -1;   // specularReflectance
    int      normalTex   = -1;   // tangent-space normal map (rgb in [0, 1], raw)
    int      bumpTex     = -1;   // height map
    float    bumpScale   = 1.f;
    int      transmissionTex = -1;   // specularTransmittance
    int      alphaTex        = -1;   // isotropic alpha, replaces alphaU and alphaV
    int      metallicTex     = -1;   // principled
    int      roughnessTex    = -1;   // principled
    int      anisotropicTex    = -1;
    int      specTintTex       = -1;
    int      specTransTex      = -1;
    int      sheenTex          = -1;
    int      sheenTintTex      = -1;
    int      flatnessTex       = -1;
    int      clearcoatTex      = -1;
    int      clearcoatGlossTex = -1;

    // mask: probability that a ray stops at the surface
    float    opacity    = 1.f;
    int      opacityTex = -1;

    HD bool hasMask() const { return opacityTex >= 0 || opacity < 1.f; }

    HD Material() {}

    HD Material(const Color3f& a, BSDFType t = BSDF_ID_DIFFUSE, float ior = 1.5f)
        : type(t), albedo(a), intIOR(ior) {}
};

} // namespace futaba
