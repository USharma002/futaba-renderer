#pragma once

#include <initializer_list>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include "proplist.h"
#include "material.cuh"
#include "rough_plastic.cuh"

namespace futaba {

// ---------------------------------------------------------------------------
// Shared property readers
// ---------------------------------------------------------------------------

/// Named IORs as in Mitsuba's documentation
inline bool lookupIOR(const std::string& name, float& ior) {
    static const std::unordered_map<std::string, float> table = {
        { "vacuum", 1.0f },     { "air", 1.000277f },     { "water", 1.333f },
        { "acrylic glass", 1.49f }, { "polypropylene", 1.49f }, { "bk7", 1.5046f },
        { "glass", 1.5f },      { "diamond", 2.419f },    { "sapphire", 1.77f },
    };
    const auto it = table.find(name);
    if (it == table.end()) return false;
    ior = it->second;
    return true;
}

/// First of the given names that is set, as a number or a named IOR
inline float readIOR(const PropertyList& props, std::initializer_list<const char*> names, float def) {
    for (const char* n : names) {
        if (!props.has(n)) continue;
        if (!props.isString(n)) return props.getFloat(n);
        float ior;
        if (!lookupIOR(props.getString(n), ior))
            throw std::runtime_error("Unknown IOR name '" + props.getString(n) +
                                     "'. Add it to lookupIOR() in material_builders.h.");
        return ior;
    }
    return def;
}

inline Color3f readColor(const PropertyList& props, std::initializer_list<const char*> names,
                         const Color3f& def) {
    for (const char* n : names)
        if (props.has(n)) return props.getColor(n);
    return def;
}

/// alpha_u / alpha_v, alpha, or Blender-style roughness (alpha = roughness^2)
inline void readAlpha(const PropertyList& props, Material& m) {
    float a = 0.1f;
    if (props.has("alpha"))          a = props.getFloat("alpha");
    else if (props.has("roughness")) a = props.getFloat("roughness") * props.getFloat("roughness");
    m.alphaU = props.getFloat("alpha_u", props.getFloat("alphaU", a));
    m.alphaV = props.getFloat("alpha_v", props.getFloat("alphaV", a));
}

inline void readDistribution(const PropertyList& props, Material& m) {
    const std::string d = props.getString("distribution", "beckmann");
    m.distribution = d == "ggx" ? MICROFACET_GGX : MICROFACET_BECKMANN;
}

/// Approximate RGB complex IOR of common metals (eta, k at ~650, 550, 450 nm)
inline bool lookupConductor(const std::string& name, Color3f& eta, Color3f& k) {
    struct Entry { Color3f eta, k; };
    static const std::unordered_map<std::string, Entry> table = {
        { "Al", { Color3f(1.65746f, 0.880369f, 0.521229f), Color3f(9.22387f, 6.26952f, 4.837f) } },
        { "Au", { Color3f(0.143119f, 0.374957f, 1.44248f), Color3f(3.98316f, 2.38572f, 1.60322f) } },
        { "Ag", { Color3f(0.155265f, 0.116723f, 0.138342f), Color3f(4.82835f, 3.12225f, 2.14696f) } },
        { "Cu", { Color3f(0.200438f, 0.924033f, 1.10221f), Color3f(3.91295f, 2.45285f, 2.14219f) } },
    };
    static const std::unordered_map<std::string, std::string> aliases = {
        { "aluminum", "Al" }, { "aluminium", "Al" }, { "gold", "Au" },
        { "silver", "Ag" },   { "copper", "Cu" },
    };
    std::string key = name;
    if (const auto a = aliases.find(name); a != aliases.end()) key = a->second;
    const auto it = table.find(key);
    if (it == table.end()) return false;
    eta = it->second.eta;
    k   = it->second.k;
    return true;
}

// ---------------------------------------------------------------------------
// Builders
// ---------------------------------------------------------------------------

inline Material make_diffuse_material(const PropertyList& props) {
    Material m;
    m.type   = BSDF_ID_DIFFUSE;
    m.albedo = readColor(props, { "albedo", "reflectance", "diffuse_reflectance",
                                  "diffuseReflectance", "kd" }, Color3f(0.5f));
    return m;
}

/// pbrt-v4: <bsdf type="diffusetransmission"> with reflectance and transmittance
inline Material make_diffuse_transmission_material(const PropertyList& props) {
    Material m;
    m.type   = BSDF_ID_DIFFUSE_TRANSMISSION;
    m.albedo = readColor(props, { "reflectance" }, Color3f(0.25f));
    m.specularTransmittance = readColor(props, { "transmittance" }, Color3f(0.25f));
    return m;
}

/// Mitsuba 3: <bsdf type="principled">. specular sets eta when eta is not given.
inline Material make_principled_material(const PropertyList& props) {
    Material m;
    m.type           = BSDF_ID_PRINCIPLED;
    m.albedo         = readColor(props, { "base_color" }, Color3f(0.5f));
    m.metallic       = props.getFloat("metallic", 0.f);
    m.roughness      = props.getFloat("roughness", 0.5f);
    m.anisotropic    = props.getFloat("anisotropic", 0.f);
    m.specTint       = props.getFloat("spec_tint", 0.f);
    m.specTrans      = props.getFloat("spec_trans", 0.f);
    m.sheen          = props.getFloat("sheen", 0.f);
    m.sheenTint      = props.getFloat("sheen_tint", 0.5f);
    m.flatness       = props.getFloat("flatness", 0.f);
    m.clearcoat      = props.getFloat("clearcoat", 0.f);
    m.clearcoatGloss = props.getFloat("clearcoat_gloss", 0.f);

    const float specular = props.getFloat("specular", 0.5f);
    m.intIOR = props.has("eta") ? props.getFloat("eta") : 2.f / (1.f - sqrtf(0.08f * specular)) - 1.f;
    m.extIOR = 1.f;
    return m;
}

inline Material make_dielectric_material(const PropertyList& props) {
    Material m;
    m.type   = BSDF_ID_DIELECTRIC;
    m.albedo = readColor(props, { "albedo", "reflectance" }, Color3f(1.f));
    m.intIOR = readIOR(props, { "intIOR", "int_ior", "ior" }, 1.5046f);
    m.extIOR = readIOR(props, { "extIOR", "ext_ior" }, 1.000277f);
    m.specularReflectance   = readColor(props, { "specular_reflectance", "specularReflectance" }, Color3f(1.f));
    m.specularTransmittance = readColor(props, { "specular_transmittance", "specularTransmittance" }, Color3f(1.f));
    return m;
}

inline Material make_rough_dielectric_material(const PropertyList& props) {
    Material m = make_dielectric_material(props);
    m.type = BSDF_ID_ROUGH_DIELECTRIC;
    readAlpha(props, m);
    readDistribution(props, m);
    return m;
}

inline Material make_thin_dielectric_material(const PropertyList& props) {
    Material m = make_dielectric_material(props);
    m.type = BSDF_ID_THIN_DIELECTRIC;
    return m;
}

/// Mitsuba's null BSDF: light passes through unchanged (boundaries of media)
inline Material make_null_material(const PropertyList&) {
    Material m;
    m.type   = BSDF_ID_NULL;
    m.albedo = Color3f(1.f);
    return m;
}

inline Material make_mirror_material(const PropertyList& props) {
    Material m;
    m.type   = BSDF_ID_MIRROR;
    m.albedo = readColor(props, { "albedo", "reflectance" }, Color3f(1.f));
    return m;
}

inline Material make_conductor_material(const PropertyList& props) {
    Material m;
    m.type   = BSDF_ID_CONDUCTOR;
    m.albedo = Color3f(0.8f);
    m.specularReflectance = readColor(props, { "specular_reflectance", "specularReflectance" }, Color3f(1.f));

    const std::string name = props.getString("material", "none");
    if (props.has("eta") || props.has("k")) {
        m.eta = readColor(props, { "eta" }, Color3f(0.f));
        m.k   = readColor(props, { "k" }, Color3f(1.f));
    } else if (name != "none" && !lookupConductor(name, m.eta, m.k)) {
        throw std::runtime_error("Unknown conductor material '" + name +
                                 "'. Add it to lookupConductor() in material_builders.h.");
    }
    m.extIOR = readIOR(props, { "extEta", "ext_eta", "extIOR", "ext_ior" }, 1.000277f);
    return m;
}

inline Material make_rough_conductor_material(const PropertyList& props) {
    Material m = make_conductor_material(props);
    m.type = BSDF_ID_ROUGH_CONDUCTOR;
    readAlpha(props, m);
    readDistribution(props, m);
    return m;
}

inline Material make_plastic_material(const PropertyList& props) {
    Material m;
    m.type   = BSDF_ID_PLASTIC;
    m.albedo = readColor(props, { "diffuse_reflectance", "diffuseReflectance", "albedo" }, Color3f(0.5f));
    m.specularReflectance = readColor(props, { "specular_reflectance", "specularReflectance" }, Color3f(1.f));
    m.intIOR    = readIOR(props, { "int_ior", "intIOR" }, 1.49f);
    m.extIOR    = readIOR(props, { "ext_ior", "extIOR" }, 1.000277f);
    m.nonlinear = props.getBoolean("nonlinear", false);
    return m;
}

inline Material make_rough_plastic_material(const PropertyList& props) {
    Material m = make_plastic_material(props);
    m.type = BSDF_ID_ROUGH_PLASTIC;
    readAlpha(props, m);
    if (m.alphaU != m.alphaV)
        throw std::runtime_error("The 'roughplastic' BSDF does not support anisotropic roughness; use 'alpha'");
    readDistribution(props, m);
    return m;
}

/// Nori: <bsdf type="microfacet"> with kd, alpha, intIOR, extIOR (Beckmann)
inline Material make_microfacet_material(const PropertyList& props) {
    Material m;
    m.type   = BSDF_ID_MICROFACET;
    m.albedo = readColor(props, { "kd" }, Color3f(0.5f));
    m.intIOR = readIOR(props, { "intIOR", "int_ior" }, 1.5046f);
    m.extIOR = readIOR(props, { "extIOR", "ext_ior" }, 1.000277f);
    readAlpha(props, m);
    m.distribution = MICROFACET_BECKMANN;
    return m;
}

// To add a BSDF: write a builder above and register its XML type name here.
using MaterialBuilderFn = Material (*)(const PropertyList&);

inline const std::unordered_map<std::string, MaterialBuilderFn>& materialBuilders() {
    static const std::unordered_map<std::string, MaterialBuilderFn> builders = {
        { "diffuse",         make_diffuse_material          },
        { "diffusetransmission", make_diffuse_transmission_material },
        { "principled",      make_principled_material       },
        { "dielectric",      make_dielectric_material       },
        { "roughdielectric", make_rough_dielectric_material },
        { "thindielectric",  make_thin_dielectric_material  },
        { "mirror",          make_mirror_material           },
        { "conductor",       make_conductor_material        },
        { "roughconductor",  make_rough_conductor_material  },
        { "plastic",         make_plastic_material          },
        { "roughplastic",    make_rough_plastic_material    },
        { "microfacet",      make_microfacet_material       },
        { "null",            make_null_material             },
    };
    return builders;
}

// Unknown types fall back to diffuse and add a warning.
inline Material makeMaterial(const std::string&        type,
                             const PropertyList&       props,
                             std::vector<std::string>& warnings)
{
    const auto it = materialBuilders().find(type);
    if (it == materialBuilders().end()) {
        warnings.push_back("Unknown BSDF type '" + type + "', using diffuse. "
                           "Add a builder to material_builders.h.");
        return make_diffuse_material(props);
    }

    return it->second(props);
}

} // namespace futaba
