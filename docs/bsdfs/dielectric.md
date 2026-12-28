# Dielectric

## Description

Smooth glass or water. Light is reflected with the Fresnel reflectance \(F(\cos\theta_o)\) and refracted otherwise:

<figure class="diagram">
<svg aria-label="Reflection and refraction at a dielectric boundary" class="dg" role="img" viewbox="0 0 640 245">
<rect fill="var(--note)" height="110" width="360" x="140" y="125"></rect>
<line class="ln" x1="140" x2="500" y1="125" y2="125"></line>
<text class="m" x="160" y="55">η<tspan baseline-shift="sub" font-size="11">ext</tspan></text>
<text class="m" x="160" y="220">η<tspan baseline-shift="sub" font-size="11">int</tspan></text>
<line class="ln dash" marker-end="url(#dg-arrow)" style="stroke: var(--muted)" x1="320" x2="320" y1="225" y2="40"></line>
<text class="m" x="328" y="44">n</text>
<line class="acc" marker-end="url(#dg-arrow-acc)" x1="320" x2="232" y1="125" y2="47"></line>
<text class="m" text-anchor="end" x="222" y="44">ω<tspan baseline-shift="sub" font-size="11">o</tspan></text>
<line class="ln" marker-end="url(#dg-arrow)" x1="320" x2="408" y1="125" y2="47"></line>
<text x="416" y="44">reflect, probability <tspan class="m">F</tspan></text>
<line class="ln" marker-end="url(#dg-arrow)" x1="320" x2="376" y1="125" y2="222"></line>
<text x="386" y="222">refract, 1 − <tspan class="m">F</tspan></text>
<path class="thin" d="M320,95 A30,30 0 0 0 297.6,105.1" style="stroke: var(--muted)"></path>
<text class="m" x="293" y="88">θ<tspan baseline-shift="sub" font-size="11">o</tspan></text>
<path class="thin" d="M320,155 A30,30 0 0 0 334.9,151" style="stroke: var(--muted)"></path>
<text class="m" x="326" y="176">θ<tspan baseline-shift="sub" font-size="11">t</tspan></text>
</svg>
<figcaption>A smooth dielectric reflects with probability \(F(\cos\theta_o)\) and otherwise refracts by Snell's law.</figcaption>
</figure>

The direction of refraction follows Snell's law with the relative index

$$
\eta = \frac{\eta_o}{\eta_i}
$$

where \(\eta_o\) and \(\eta_i\) are the indices on the sides of \(\omega_o\) and \(\omega_i\). Entering the glass, this is \(\eta_\text{ext} / \eta_\text{int}\). Beyond the critical angle \(F = 1\) and all light is reflected.

## Sampling

| Lobe | Probability | Weight |
|---|---|---|
| Reflection | \(F\) | Tint |
| Refraction | \(1 - F\) | Tint \(\times\,\eta^2\) |

The factor \(\eta^2\) is there because radiance is squeezed into a smaller solid angle inside a denser medium. Both lobes are deltas.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `int_ior` | float or name | 1.5046 (`bk7`) | Index inside; names such as `water`, `diamond`, `bk7` |
| `ext_ior` | float or name | 1.000277 (`air`) | Index outside |
| `reflectance` | colour | 1 | Tint of both reflection and transmission |
| `specular_reflectance` | colour or texture | 1 | Tint of reflection only |
| `specular_transmittance` | colour or texture | 1 | Tint of transmission only, such as coloured glass |

## Files

- `src/bsdfs/dielectric.cuh`
- `src/core/common.cuh` (`fresnel`)

## API

[`Dielectric`](../api/bsdf.md#api-BSDF-models), [`fresnel`](../api/math.md#api-fresnel).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_dielectric_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_dielectric_ref.jpg"/>
</div>
<figcaption>Glass, index 1.5. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_dielectric_tint_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_dielectric_tint_ref.jpg"/>
</div>
<figcaption>Glass, index 1.5, specular transmittance (0.9, 0.25, 0.2). Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
