# Phase functions

## Description

A phase function is the medium's counterpart of a BSDF: the distribution of directions light scatters into at a point in a [medium](../media/index.md). It is set by the `<phase>` child of a `<medium>`. Phase functions have the same three functions as BSDF models, with \(\omega_o\) pointing back along the incoming ray:

- `p(wo, wi)` returns the value for each colour channel,
- `pdf(wo, wi)` returns the solid-angle density of `sample()`,
- `sample(wo, u)` picks \(\omega_i\) and returns it with its value and density.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 177" aria-label="Light travels right. The outgoing direction makes a small physical angle α with forward travel and a larger angle θ with the backward direction ωo.">
  <path class="ln" d="M25 120 H139" marker-end="url(#dg-arrow)"/>
  <path class="ln dash" d="M266 120 H522" marker-end="url(#dg-arrow)"/>
  <g class="acc" marker-end="url(#dg-arrow-acc)">
    <path d="M266 120 H151"/>
    <path d="M266 120 L399 20"/>
  </g>
  <path class="ln" d="M219 120 A47 47 0 0 1 303.6 91.8"/>
  <path class="ln" d="M329.2 72.6 A79 79 0 0 1 345 120"/>
  <circle cx="266" cy="120" r="3.5"/>
  <text x="26" y="106">Incoming light</text>
  <text x="416" y="106">Forward</text>
  <text x="266" y="150" text-anchor="middle">Scattering point</text>
  <text class="m" x="172" y="106">ωₒ</text>
  <text class="m" x="407" y="26">ωᵢ</text>
  <text class="m" x="237" y="62">θ</text>
  <text class="m" x="353" y="94">α</text>
</svg>
<figcaption>The physical scattering angle \(\alpha\) starts from the direction of travel. Futaba measures \(\theta\) from \(\omega_o\), which points back along the ray. Thus \(\theta = \pi - \alpha\), and straight ahead gives \(\omega_o \cdot \omega_i = -1\).</figcaption>
</figure>

To add a phase function: write a struct with `p`, `pdf` and `sample`, add a [`PhaseType`](../api/media.md#api-PhaseType) and a `case` that creates it to each `switch` in `phase.cuh`, and read its XML name in `parseMedium`.

## Files

- `src/phase/phase.cuh`
- `src/phase/phase_sample.cuh`
- `src/parser/scene_parser.cpp` (`parseMedium`)

## API

[`PhaseFunction`](../api/media.md#api-PhaseFunction), [`PhaseType`](../api/media.md#api-PhaseType), [`PhaseFunctionSample`](../api/media.md#api-PhaseFunctionSample), [`HGPhaseFunction`](../api/media.md#api-HGPhaseFunction), [`IsotropicPhaseFunction`](../api/media.md#api-IsotropicPhaseFunction). All entries: [Participating media API](../api/media.md).

## Models

| Model | XML type | Summary |
|---|---|---|
| [Isotropic](isotropic.md) | `isotropic` | Scatters equally in all directions |
| [Henyey–Greenstein](henyey-greenstein.md) | `hg` | Forward or backward lobe set by \(g\), per colour channel |
