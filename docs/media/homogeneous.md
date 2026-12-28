# Homogeneous medium

## Description

A homogeneous medium has the same \(\sigma_a\) and \(\sigma_s\) everywhere. Its transmittance over a distance \(t\) has a closed form for each colour channel:

$$
T(t) = e^{-\sigma_t t}, \qquad \sigma_t = \sigma_a + \sigma_s
$$

Scenes use Mitsuba 3's parameters, converted when the scene is loaded:

$$
\begin{aligned}
\sigma_s &= \text{albedo} \cdot \text{sigma\_t} \cdot \text{scale} \\
\sigma_a &= (1 - \text{albedo}) \cdot \text{sigma\_t} \cdot \text{scale}
\end{aligned}
$$

`scale` converts the coefficients to the scene's units. For example, coefficients measured per millimetre need a scale of 1000 in a scene in metres.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `sigma_t` | float or colour | 1 | Extinction coefficient \(\sigma_t\) |
| `albedo` | float or colour | 0.75 | Single-scattering albedo \(\sigma_s / \sigma_t\) |
| `scale` | float | 1 | Multiplies \(\sigma_t\) |
| `<phase>` | child | isotropic | [Isotropic](../phase/isotropic.md) or [Henyey–Greenstein](../phase/henyey-greenstein.md) |

## Files

- `src/medium/homogeneous.cuh`
- `src/parser/scene_parser_media.cpp` (`parseMedium`)

## API

[`HomogeneousMedium`](../api/media.md#api-HomogeneousMedium).

All entries: [Participating media API](../api/media.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/cbox_volume_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/cbox_volume_ref.jpg"/>
</div>
<figcaption>Two coloured homogeneous media in the Cornell box, bounded by null shapes. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
