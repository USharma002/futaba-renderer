# Thin dielectric

## Description

A sheet of glass so thin that the ray leaves it at the point it entered, such as a window pane modelled as a single surface. Light bounces back and forth inside the sheet; summing the geometric series of those bounces gives the total reflectance

$$
R = F + \frac{(1 - F)^2 F}{1 - F^2} = \frac{2F}{1 + F},
$$

and the rest, \(1 - R\), passes through. Because the two faces are parallel, the transmitted ray continues in its original direction, \(\omega_i = -\omega_o\), without being bent. Sampling picks reflection with probability \(R\); both lobes are deltas.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 226" aria-label="Multiple reflections inside a parallel glass sheet reduce to reflection or straight transmission at one point in Futaba.">
  <g text-anchor="middle" class="label">
    <text x="137" y="19">Parallel faces</text>
    <text x="420" y="19">Thin dielectric</text>
  </g>
  <rect x="12" y="88" width="250" height="52" fill="var(--note)"/>
  <path class="ln" d="M12 88 H262 M12 140 H262 M298 114 H542"/>
  <path class="thin" d="M280 30 V210"/>
  <g class="ln" marker-end="url(#dg-arrow)">
    <path d="M23 34 L83 88"/>
    <path d="M83 88 L143 34"/>
    <path d="M334 37 L420 114"/>
    <path d="M420 114 L506 37"/>
  </g>
  <g class="acc" marker-end="url(#dg-arrow-acc)">
    <path d="M83 88 L113 140 L173 194"/>
    <path d="M113 140 L143 88 L203 34"/>
    <path d="M143 88 L173 140 L233 194"/>
    <path d="M420 114 L506 191"/>
  </g>
  <path class="acc dash" d="M173 140 L203 88 L233 140"/>
  <circle cx="420" cy="114" r="3"/>
  <text class="m" x="514" y="42">R</text>
  <text class="m" x="457" y="208">1 − R</text>
</svg>
<figcaption>Each internal bounce can send more light out of either face. Futaba sums these paths into two probabilities and ignores the sideways displacement through the sheet.</figcaption>
</figure>

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `int_ior`, `ext_ior`, `reflectance` |  |  | As [dielectric](dielectric.md) |

## Files

- `src/bsdfs/thin_dielectric.cuh`

## API

[`ThinDielectric`](../api/bsdf.md#api-BSDF-models). All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_thindielectric_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_thindielectric_ref.jpg"/>
</div>
<figcaption>Thin glass shell, index 1.5. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
