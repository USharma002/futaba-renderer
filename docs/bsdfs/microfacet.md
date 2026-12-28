# Microfacet (Nori)

## Description

The model from the Nori educational renderer: a Lambertian term plus a Beckmann specular lobe.

$$
f(\omega_o, \omega_i) = \frac{k_d}{\pi} + k_s\,\frac{F(\omega_i \cdot \omega_h)\,D(\omega_h)\,G(\omega_o, \omega_i)}{4\cos\theta_o\cos\theta_i}
$$

The specular weight is chosen to conserve energy, \(k_s = 1 - \max(k_d)\).

## Sampling

The specular lobe is chosen with probability \(k_s\) and the cosine hemisphere otherwise. The density is the mixture of both:

$$
p(\omega_i) = k_s\,\frac{D(\omega_h)\cos\theta_h}{4\,(\omega_i \cdot \omega_h)} + (1 - k_s)\,\frac{\cos\theta_i}{\pi}
$$

!!! note

    Mitsuba has no such model. The comparison uses an equal blend of a diffuse BSDF with \(2k_d\) and a rough plastic without a diffuse part and with specular reflectance \(2k_s\).

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `kd` | colour | 0.5 | Diffuse colour |
| `alpha`, or `alpha_u` and `alpha_v` | float | 0.1 | Beckmann roughness: isotropic, or along the two tangents |
| `intIOR`, `extIOR` | float | 1.5046, 1.000277 | Indices for the Fresnel term |

## Files

- `src/bsdfs/microfacet.cuh`
- `src/bsdfs/microfacet_distribution.cuh`

## API

[`Microfacet`](../api/bsdf.md#api-BSDF-models), [`MicrofacetDistribution`](../api/bsdf.md#api-MicrofacetDistribution).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_microfacet_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_microfacet_ref.jpg"/>
</div>
<figcaption>Nori microfacet, kd (0.3, 0.2, 0.5), alpha 0.1. Left: Futaba, right: Mitsuba 3 (blend of diffuse and rough plastic).</figcaption>
</figure>
