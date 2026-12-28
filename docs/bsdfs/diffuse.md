# Diffuse

## Description

The Lambertian BRDF reflects equally in all directions above the surface:

$$
f(\omega_o, \omega_i) = \frac{\rho}{\pi}
$$

\(\omega_i\) is sampled from the cosine-weighted hemisphere:

$$
p(\omega_i) = \frac{\cos\theta_i}{\pi}
$$

The sample weight \(f\cos\theta_i / p\) is then exactly \(\rho\). Both directions must be above the surface; otherwise the value is 0.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `reflectance` (Nori `albedo`) | colour or texture | 0.5 | \(\rho\) |

## Files

- `src/bsdfs/diffuse.cuh`

## API

[`Diffuse`](../api/bsdf.md#api-BSDF-models).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_diffuse_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_diffuse_ref.jpg"/>
</div>
<figcaption>Diffuse, reflectance (0.7, 0.25, 0.2). Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
