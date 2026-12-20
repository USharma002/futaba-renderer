# Rough plastic

## Description

The same layering as [plastic](plastic.md), with a rough coat. The specular part is the microfacet reflection of a dielectric,

$$
f_\text{spec} = \frac{s\,F(\omega_o\cdot\omega_h)\,D(\omega_h)\,G}{4\cos\theta_o\cos\theta_i},
$$

and the diffuse part uses, instead of \(1 - F\), the transmittance of the rough coat \(T(\cos\theta)\), the fraction of light that gets through it at each angle. \(T\) and the coat's internal reflectance have no closed form; `precomputeRoughPlastic()` integrates them numerically when the scene is loaded and stores \(T\) as a table over \(\cos\theta\), read with linear interpolation. Sampling chooses the specular lobe with a probability based on \(1 - T(\cos\theta_o)\) and the two weights, and the density is the mixture of both lobes.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `diffuse_reflectance`, `specular_reflectance`, `int_ior`, `ext_ior`, `nonlinear` |  |  | As [plastic](plastic.md) |
| `distribution` | string | `beckmann` | `beckmann` or `ggx` |
| `alpha` | float | 0.1 | Roughness of the coat; isotropic only, as in Mitsuba (`alpha_u` ≠ `alpha_v` is an error) |

## Files

- `src/bsdfs/rough_plastic.cuh`
- `src/bsdfs/microfacet_distribution.cuh`

## API

[`RoughPlastic`](../api/bsdf.md#api-BSDF-models), [`precomputeRoughPlastic`](../api/bsdf.md#api-precomputeRoughPlastic), [`MicrofacetDistribution`](../api/bsdf.md#api-MicrofacetDistribution). All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_roughplastic_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_roughplastic_ref.jpg"/>
</div>
<figcaption>Green rough plastic, Beckmann, alpha 0.15. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
