# Diffuse transmission

## Description

A thin, scattering sheet such as a leaf or paper, as in pbrt-v4. It reflects diffusely on the side of \(\omega_o\) and transmits diffusely to the other side:

$$
f(\omega_o, \omega_i) = \begin{cases}
R / \pi & \text{same side} \\
T / \pi & \text{other side}
\end{cases}
$$

Both faces behave the same, so the model needs no `twosided` wrapper.

## Sampling

Reflection is chosen with probability

$$
p_R = \frac{Y(R)}{Y(R) + Y(T)}
$$

where \(Y\) is the luminance. A cosine-weighted direction on the chosen side follows:

| Side | Density \(p(\omega_i)\) | Weight \(f\,\lvert\cos\theta_i\rvert / p\) |
|---|---|---|
| Reflection | \(p_R\,\lvert\cos\theta_i\rvert / \pi\) | \(R / p_R\) |
| Transmission | \((1 - p_R)\,\lvert\cos\theta_i\rvert / \pi\) | \(T / (1 - p_R)\) |

!!! note

    Mitsuba 3 has no such model. The reference implements these equations as a Python BSDF plugin.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `reflectance` | colour or texture | 0.25 | \(R\) |
| `transmittance` | colour or texture | 0.25 | \(T\) |

## Files

- `src/bsdfs/diffuse_transmission.cuh`

## API

[`DiffuseTransmission`](../api/bsdf.md#api-BSDF-models).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_diffusetransmission_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_diffusetransmission_ref.jpg"/>
</div>
<figcaption>Diffuse transmission, reflectance (0.3, 0.5, 0.1), transmittance (0.2, 0.6, 0.1). Left: Futaba, right: Mitsuba 3 (Python plugin).</figcaption>
</figure>
