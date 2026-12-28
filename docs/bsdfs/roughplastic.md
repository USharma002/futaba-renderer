# Rough plastic

## Description

The same layering as [plastic](plastic.md), with a rough coat. The specular part is the microfacet reflection of a dielectric:

$$
f_\text{spec} = \frac{s\,F(\omega_o \cdot \omega_h)\,D(\omega_h)\,G(\omega_o, \omega_i)}{4\cos\theta_o\cos\theta_i}
$$

The diffuse part is that of plastic, with \(1 - F\) replaced by \(T(\cos\theta)\), the fraction of light that gets through the rough coat at each angle:

$$
f_\text{diffuse} = \frac{1}{\pi}
\left(\frac{\eta_\text{ext}}{\eta_\text{int}}\right)^{\!2}
T(\cos\theta_o)\,T(\cos\theta_i)\,
\frac{\rho}{1 - \bar F_\text{int}}
$$

\(T\) and \(\bar F_\text{int}\) have no closed form. `precomputeRoughPlastic()` integrates them numerically when the scene is loaded and stores \(T\) as a table over \(\cos\theta\).

## Sampling

The specular lobe is chosen with a probability based on \(1 - T(\cos\theta_o)\) and the two reflectances, and the cosine hemisphere otherwise. The density is the mixture of both.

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

[`RoughPlastic`](../api/bsdf.md#api-BSDF-models), [`precomputeRoughPlastic`](../api/bsdf.md#api-precomputeRoughPlastic), [`MicrofacetDistribution`](../api/bsdf.md#api-MicrofacetDistribution).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_roughplastic_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_roughplastic_ref.jpg"/>
</div>
<figcaption>Green rough plastic, Beckmann, alpha 0.15. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
