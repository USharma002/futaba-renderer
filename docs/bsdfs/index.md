# BSDFs

## Description

Every shape instance refers to a `Material`: a flat record of parameters for all BSDF types. At a hit, `Scene::bsdf()` builds a `BSDF` from the shading frame and the material, with textured values looked up. It converts directions to the local frame, creates the model and converts the sample back to world space. Models expose three functions:

- `sample(wo, bs, u)` picks \(\omega_i\) and returns the weight \(f\,|\cos\theta_i| / p\),
- `eval(wo, bs)` returns \(f(\omega_o, \omega_i)\) without the cosine; the dispatcher `BSDF::eval` multiplies it by \(|\cos\theta_i|\),
- `pdf(wo, bs)` returns the solid-angle density of `sample()`.

Delta lobes return zero from `eval` and `pdf`; their flags tell the integrator to skip NEE at that vertex.

The rough models share `MicrofacetDistribution`: GGX or Beckmann, isotropic or anisotropic (`alpha_u`, `alpha_v`), with the normal distribution \(D(\omega_h)\), Smith's shadowing \(G\), and sampling of \(\omega_h\) with density \(D(\omega_h)\cos\theta_h\). With an `alpha` texture the roughness varies over the surface; rough plastic's coat transmittance table is computed once, at the texture's mean alpha.

The `twosided` wrapper is handled by the dispatcher: a hit on the back face is shaded as if on the front, by flipping \(\omega_o\) and \(\omega_i\) into the upper hemisphere. `normalmap` and `bumpmap` change the shading frame before the BSDF is built; see [Textures](../features/textures.md).

To add a model: write a struct with `eval`, `pdf` and `sample` in the local frame, add a `case` that creates it to each `switch` in `bsdf.cuh`, add its parameters to `Material`, and register a builder for its XML name in `materialBuilders()`.

## Files

- `src/bsdfs/bsdf.cuh`
- `src/bsdfs/bsdf_sample.cuh`
- `src/bsdfs/microfacet_distribution.cuh`
- `src/materials/material.cuh`
- `src/parser/material_builders.h`

## API

[`BSDF`](../api/bsdf.md#api-BSDF), [`BSDFSample`](../api/bsdf.md#api-BSDFSample), [`BxDFFlags`](../api/bsdf.md#api-BxDFFlags), [BSDF models](../api/bsdf.md#api-BSDF-models), [`MicrofacetDistribution`](../api/bsdf.md#api-MicrofacetDistribution), [`Material`](../api/bsdf.md#api-Material), [`precomputeRoughPlastic`](../api/bsdf.md#api-precomputeRoughPlastic). All entries: [BSDFs API](../api/bsdf.md).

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
| [Microfacet (Nori)](microfacet.md) | `microfacet` | Diffuse + glossy | Nori's diffuse plus Beckmann model |
| [Null](null.md) | `null` | Delta | Invisible boundary, for media |
| [Mask](mask.md) | `mask` | — | Wrapper: the ray passes through with probability 1 − opacity |
| Two-sided | `twosided` | — | Wrapper: both faces use the front side |

## Renders

Every model is in the materials scene, on a checkerboard-textured floor, against Mitsuba 3 at the same sample count:

<figure>
<div class="compare">
<img alt="Futaba" src="../images/materials_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/materials_ref.jpg"/>
</div>
<figcaption>Every BSDF model in one scene on a checkerboard floor. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
