# BSDFs

## Description

Every shape instance refers to a `Material`, a flat record of parameters for all BSDF types. At a hit, `Scene::bsdf()` builds a `BSDF` from the shading frame and the material, with textured values looked up. The `BSDF` converts directions to the [local frame](../math/frame.md), creates the model and converts the sample back to world space.

Models expose three functions:

- `sample(wo, bs, u)` picks \(\omega_i\) and returns the weight \(f\,\lvert\cos\theta_i\rvert / p\).
- `eval(wo, wi)` returns \(f(\omega_o, \omega_i)\) without the cosine. The dispatcher `BSDF::eval` multiplies it by \(\lvert\cos\theta_i\rvert\).
- `pdf(wo, wi)` returns the solid-angle density of `sample()`.

Delta lobes return zero from `eval` and `pdf`. Their flags tell the integrator to skip NEE at that vertex.

## Microfacet distribution

The rough models share `MicrofacetDistribution`. It is GGX or Beckmann, isotropic or anisotropic (`alpha_u`, `alpha_v`), and provides

- the normal distribution \(D(\omega_h)\),
- Smith's shadowing term \(G(\omega_o, \omega_i)\),
- sampling of \(\omega_h\) with density \(D(\omega_h)\cos\theta_h\).

With an `alpha` texture the roughness varies over the surface. Rough plastic's coat transmittance table is still computed only once, at the texture's mean alpha.

## Wrappers

- `twosided` shades a hit on the back face as if on the front, by flipping \(\omega_o\) and \(\omega_i\) into the upper hemisphere.
- `mask` lets some rays pass through; see [Mask](mask.md).
- `normalmap` and `bumpmap` change the shading frame before the BSDF is built; see [Normal map](../features/normalmap.md) and [Bump map](../features/bumpmap.md).

## Models

Each model has its own page with its equations, parameters and a comparison with Mitsuba 3 in Mitsuba's material preview scene.

| Model | XML type | Lobes | Summary |
|---|---|---|---|
| [Diffuse](diffuse.md) | `diffuse` | Diffuse | Lambertian, cosine-weighted sampling |
| [Diffuse transmission](diffusetransmission.md) | `diffusetransmission` | Diffuse | Lambertian reflection and transmission, for leaves and paper (pbrt-v4) |
| [Mirror](mirror.md) | `mirror` | Delta | Ideal reflection without Fresnel (Nori) |
| [Conductor](conductor.md) | `conductor` | Delta | Smooth metal, complex Fresnel |
| [Rough conductor](roughconductor.md) | `roughconductor` | Glossy | Microfacet metal (Walter et al. 2007) |
| [Plastic](plastic.md) | `plastic` | Delta + diffuse | Smooth dielectric coat over a diffuse base |
| [Rough plastic](roughplastic.md) | `roughplastic` | Glossy + diffuse | Rough coat over a diffuse base |
| [Dielectric](dielectric.md) | `dielectric` | Delta | Smooth glass: reflection or refraction |
| [Rough dielectric](roughdielectric.md) | `roughdielectric` | Glossy | Microfacet glass (Walter et al. 2007) |
| [Thin dielectric](thindielectric.md) | `thindielectric` | Delta | Thin sheet: reflection or straight transmission |
| [Disney principled](principled.md) | `principled` | Diffuse + glossy | Diffuse, metal, clearcoat, sheen and glass in one material (Burley 2012, 2015) |
| [Microfacet (Nori)](microfacet.md) | `microfacet` | Diffuse + glossy | Nori's diffuse plus Beckmann model |
| [Null](null.md) | `null` | Delta | Invisible boundary, for media |
| [Mask](mask.md) | `mask` | — | Wrapper: the ray passes through with probability 1 − opacity |
| Two-sided | `twosided` | — | Wrapper: both faces use the front side |

## Files

- `src/bsdfs/bsdf.cuh`
- `src/bsdfs/bsdf_sample.cuh`
- `src/bsdfs/microfacet_distribution.cuh`
- `src/materials/material.cuh`
- `src/parser/material_builders.h`

## API

[`BSDF`](../api/bsdf.md#api-BSDF), [`BSDFSample`](../api/bsdf.md#api-BSDFSample), [`BxDFFlags`](../api/bsdf.md#api-BxDFFlags), [BSDF models](../api/bsdf.md#api-BSDF-models), [`MicrofacetDistribution`](../api/bsdf.md#api-MicrofacetDistribution), [`Material`](../api/bsdf.md#api-Material), [`precomputeRoughPlastic`](../api/bsdf.md#api-precomputeRoughPlastic).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

Every model is in the materials scene, on a checkerboard-textured floor, against Mitsuba 3 at the same sample count:

<figure>
<div class="compare">
<img alt="Futaba" src="../images/materials_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/materials_ref.jpg"/>
</div>
<figcaption>Every BSDF model in one scene on a checkerboard floor. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
