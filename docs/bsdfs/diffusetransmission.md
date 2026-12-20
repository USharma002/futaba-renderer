# Diffuse transmission

## Description

A thin, scattering sheet such as a leaf or paper, as in pbrt-v4: Lambertian reflection on the side of \(\omega_o\) and Lambertian transmission to the other side,

$$
f(\omega_o, \omega_i) = \begin{cases} R/\pi & \cos\theta_o\cos\theta_i > 0,\\ T/\pi & \text{otherwise.}\end{cases}
$$

Sampling picks reflection with probability \(p_R = Y(R)/(Y(R) + Y(T))\), with \(Y\) the luminance, then a cosine-weighted direction on the chosen side, so

$$
p(\omega_i) = \begin{cases} p_R\,|\cos\theta_i|/\pi & \text{reflection},\\ (1 - p_R)\,|\cos\theta_i|/\pi & \text{transmission,}\end{cases}
$$

and the sample weight \(f\,|\cos\theta_i|/p\) is \(R/p_R\) or \(T/(1 - p_R)\). Both sides behave the same, so the model needs no `twosided` wrapper.

Mitsuba 3 has no such model; the reference implements the equations above as a Python BSDF plugin.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `reflectance` | colour or texture | 0.25 | \(R\) |
| `transmittance` | colour or texture | 0.25 | \(T\) |

## Files

- `src/bsdfs/diffuse_transmission.cuh`

## API

[`DiffuseTransmission`](../api/bsdf.md#api-BSDF-models). All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_diffusetransmission_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_diffusetransmission_ref.jpg"/>
</div>
<figcaption>Diffuse transmission, reflectance (0.3, 0.5, 0.1), transmittance (0.2, 0.6, 0.1). Left: Futaba, right: Mitsuba 3 (Python plugin).</figcaption>
</figure>
