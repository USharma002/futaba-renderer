# Rough dielectric

## Description

Frosted glass: the microfacet model of Walter et al. (2007) for both reflection and refraction. Reflection is the same as for a [rough conductor](roughconductor.md), with the dielectric Fresnel term. Refraction is

$$
f_t(\omega_o, \omega_i) =
\frac{\lvert\omega_o \cdot \omega_h\rvert\,\lvert\omega_i \cdot \omega_h\rvert}{\lvert\cos\theta_o\rvert\,\lvert\cos\theta_i\rvert}
\cdot
\frac{(1 - F)\,D(\omega_h)\,G(\omega_o, \omega_i)}{\bigl(\omega_o \cdot \omega_h + \eta\,(\omega_i \cdot \omega_h)\bigr)^2}
$$

- \(\eta = \eta_i / \eta_o\) is the index on the side of \(\omega_i\) relative to the side of \(\omega_o\).
- \(\omega_h\) is the half vector for refraction, \(-(\omega_o + \eta\,\omega_i)\) normalised.

## Sampling

1. Choose reflection with probability \(F(\cos\theta_o)\), clamped to \([0.05, 0.95]\), and refraction otherwise.
2. Draw \(\omega_h\) and reflect or refract \(\omega_o\) about it.

The normal is sampled with slightly widened roughness (Walter's correction), which lowers the largest sample weights at grazing angles.

!!! note

    Mitsuba 3 samples only the microfacet normals visible from \(\omega_o\) by default. Both converge to the same image, but at equal sample counts Futaba's rough glass is noisier, especially at grazing angles.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `int_ior`, `ext_ior`, `reflectance` |  |  | As [dielectric](dielectric.md) |
| `distribution` | string | `beckmann` | `beckmann` or `ggx` |
| `alpha`, or `alpha_u` and `alpha_v` | float | 0.1 | Roughness |

## Files

- `src/bsdfs/rough_dielectric.cuh`
- `src/bsdfs/microfacet_distribution.cuh`

## API

[`RoughDielectric`](../api/bsdf.md#api-BSDF-models), [`MicrofacetDistribution`](../api/bsdf.md#api-MicrofacetDistribution).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_roughdielectric_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_roughdielectric_ref.jpg"/>
</div>
<figcaption>Rough glass, Beckmann, alpha 0.15. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
