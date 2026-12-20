# Rough conductor

## Description

A rough metal is a surface of tiny mirror facets whose normals \(\omega_h\) follow a microfacet distribution \(D\). The Cook–Torrance BRDF of Walter et al. (2007) is

$$
f(\omega_o, \omega_i) = \frac{s\,F_\text{cond}(\omega_o\cdot\omega_h)\,D(\omega_h)\,G(\omega_o, \omega_i, \omega_h)}{4\cos\theta_o\cos\theta_i}, \qquad \omega_h = \frac{\omega_o + \omega_i}{\lVert\omega_o + \omega_i\rVert},
$$

where \(G\) is Smith's shadowing–masking term. Sampling draws \(\omega_h\) with density \(D(\omega_h)\cos\theta_h\) and reflects \(\omega_o\) about it; the change of variables from half vector to \(\omega_i\) gives

$$
p(\omega_i) = \frac{D(\omega_h)\cos\theta_h}{4\,(\omega_i\cdot\omega_h)}.
$$

GGX has longer tails than Beckmann, so highlights fade out more gradually. With `alpha_u` \(\ne\) `alpha_v` the highlight is stretched along the tangent, as on brushed metal.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 520 212" aria-label="The tilted facet normal bisects the two directions. The average surface normal is vertical.">
  <path class="hdr" d="M16 167 L62 149 L99 173 L132 157 L163 166 L193 141 L287 171.5 L329 146 L365 160 L409 138 L463 169 L504 155 V197 H16 Z"/>
  <path class="ln dash" d="M16 153 H504 M230 153 V15" marker-end="url(#dg-arrow)"/>
  <path class="acc" d="M193 141 L287 171.5"/>
  <path class="acc" d="M230 153 L272 24" marker-end="url(#dg-arrow-acc)"/>
  <g class="ln" marker-end="url(#dg-arrow)">
    <path d="M230 153 L153 30"/>
    <path d="M230 153 L393 87"/>
  </g>
  <path class="ln" d="M207.7 117.4 A42 42 0 0 1 269 137.3"/>
  <circle cx="230" cy="153" r="3"/>
  <text class="m" x="132" y="27">ωₒ</text>
  <text class="m" x="400" y="87">ωᵢ</text>
  <text class="m" x="214" y="21">n</text>
  <text class="m" x="282" y="26">ωₕ</text>
  <text x="306" y="26">Facet normal</text>
  <text class="m" x="215" y="98">θ</text>
  <text class="m" x="268" y="119">θ</text>
</svg>
<figcaption>The sampled facet acts like a tiny mirror. Its normal \(\omega_h\) bisects the angle between the two directions. Tilting the facet changes the reflection even when the surface normal \(n\) stays fixed.</figcaption>
</figure>

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `material`, `eta`, `k`, `specular_reflectance`, `ext_eta` |  |  | As [conductor](conductor.md) |
| `distribution` | string | `beckmann` | `beckmann` or `ggx` |
| `alpha`, or `alpha_u` and `alpha_v` | float | 0.1 | Roughness: isotropic, or along the two tangents |

## Files

- `src/bsdfs/rough_conductor.cuh`
- `src/bsdfs/microfacet_distribution.cuh`

## API

[`RoughConductor`](../api/bsdf.md#api-BSDF-models), [`MicrofacetDistribution`](../api/bsdf.md#api-MicrofacetDistribution). All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_roughconductor_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_roughconductor_ref.jpg"/>
</div>
<figcaption>Rough gold, GGX, alpha 0.15. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
