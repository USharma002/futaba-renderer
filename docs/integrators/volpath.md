# Volumetric path tracer

## Description

The [path tracer](path.md) extended with [participating media](../media/index.md). The path keeps the index of the medium it is in, starting from the medium at the ray origin (see [medium interfaces](../media/interfaces.md)), and updates it whenever it crosses a shape that has a [medium interface](../media/interfaces.md).

## Free flight in a homogeneous medium

Each step samples a free-flight distance before the surface is handled. A colour channel \(c\) is chosen with probability \(\tfrac{1}{3}\) and the distance is sampled from its transmittance, \(t = -\ln(1 - \xi)/\sigma_{t,c}\). Any channel could have produced \(t\), so its density is the average over the channels, and the throughput is weighted by

$$
\text{scatter } (t < t_\text{surface}):\ \frac{\sigma_s\,T(t)}{\tfrac{1}{3}\sum_c \sigma_{t,c} T_c(t)}, \qquad \text{surface}:\ \frac{T(t_\text{surface})}{\tfrac{1}{3}\sum_c T_c(t_\text{surface})},
$$

which equals \(\sigma_s/\sigma_t\) and 1 when the medium is grey.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 202" aria-label="Two rays in a homogeneous medium. One scatters before the surface and the other reaches the surface before its sampled distance.">
  <rect x="42" y="28" width="336" height="151" fill="var(--note)"/>
  <path class="ln" d="M378 27 V180"/>
  <text x="378" y="18" text-anchor="middle">Surface</text>
  <path class="thin dash" d="M212 85 H378 M378 151 H489"/>
  <g class="acc" marker-end="url(#dg-arrow-acc)">
    <path d="M42 85 H212"/>
    <path d="M212 85 L280 39"/>
    <path d="M42 151 H378"/>
  </g>
  <circle cx="212" cy="85" r="4" fill="var(--warn)"/>
  <circle cx="378" cy="151" r="4"/>
  <circle cx="489" cy="151" r="4" fill="var(--page)" stroke="var(--muted)"/>
  <text x="59" y="70">Scatter first</text>
  <text x="59" y="136">Reach surface first</text>
  <text x="212" y="106" text-anchor="middle">Sampled distance</text>
  <text x="490" y="175" text-anchor="middle">Unused sample</text>
</svg>
<figcaption>The nearest surface limits the flight. A shorter sampled distance gives a scattering point and a new direction. Otherwise the tracer handles the surface and discards the rest of the sampled flight.</figcaption>
</figure>

## Tracking in a grid medium

The tracking itself lives in the medium: `Medium::sample` returns the first real scattering point or reports that the ray reached the surface, and `Medium::transmittance` serves shadow rays. In a [grid medium](../media/heterogeneous.md) the free-flight distance has no closed form, so it is found by delta tracking. Tentative collisions are sampled with a majorant \(\bar\sigma\), one value for all channels that is at least \(\sigma_t\) everywhere in the current block of the grid's [majorant grid](../api/media.md#api-MajorantGrid). At each one the null coefficient \(\sigma_n = \bar\sigma - \sigma_t(p)\) makes up the difference, and the path either scatters or passes through a null collision. Absorption is not sampled; with probabilities from the channels' averages, \(P_s = \bar\sigma_s / (\bar\sigma_s + \bar\sigma_n)\), the throughput is weighted by

$$
\text{scatter}: \frac{\sigma_s(p)}{\bar\sigma\,P_s}, \qquad \text{null}: \frac{\sigma_n(p)}{\bar\sigma\,(1 - P_s)},
$$

which is 1 for a grey medium with albedo 1. This is a form of spectral tracking (Kutz et al. 2017) that leaves out the absorption event. Shadow rays use ratio tracking: each tentative collision multiplies the transmittance by \(\sigma_n(p)/\bar\sigma\).

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 201" aria-label="Delta tracking passes through two null events and scatters at the third candidate. Ratio tracking multiplies three factors along a straight shadow ray.">
  <rect x="124" y="18" width="330" height="162" rx="5" fill="var(--note)"/>
  <path fill="var(--active)" d="M171 18 H405 V180 H171 Z"/>
  <path fill="var(--fog)" d="M277 18 H356 V180 H277 Z"/>
  <text x="10" y="73">Delta tracking</text>
  <text x="10" y="146">Ratio tracking</text>
  <path class="ln" d="M111 69 H322"/>
  <path class="acc" d="M322 69 L390 26" marker-end="url(#dg-arrow-acc)"/>
  <path class="ln dash" d="M111 142 H488" marker-end="url(#dg-arrow)"/>
  <g fill="var(--page)" stroke="var(--warn)" stroke-width="1.5">
    <circle cx="192" cy="69" r="4"/>
    <circle cx="241" cy="69" r="4"/>
    <circle cx="322" cy="69" r="4" fill="var(--warn)"/>
  </g>
  <g fill="var(--ink)">
    <circle cx="192" cy="142" r="3"/>
    <circle cx="241" cy="142" r="3"/>
    <circle cx="322" cy="142" r="3"/>
  </g>
  <g text-anchor="middle">
    <text x="216" y="52">Null events</text>
    <text x="322" y="91">Scatter</text>
    <text x="192" y="127">× 0.8</text>
    <text x="241" y="127">× 0.6</text>
    <text x="322" y="127">× 0.25</text>
  </g>
  <text x="496" y="146">0.12</text>
</svg>
<figcaption>For comparison, both rays use the same candidate positions. Delta tracking samples a scattering event or a null event at each point. Ratio tracking keeps the shadow ray straight and multiplies the factors for each color channel. Here one channel gives 0.8 × 0.6 × 0.25 = 0.12.</figcaption>
</figure>

## Lighting at a scattering point

At a scattering point the path samples the [phase function](../media/index.md) for its next direction.

Next event estimation works at scattering points as at surfaces, with the phase function in place of the BSDF and the same MIS weights. Shadow rays multiply the transmittance of every medium they cross, stepping through null boundaries and, with probability \(1 - \alpha\), masked surfaces; any other surface blocks them, as in Mitsuba, so light reaches a medium inside glass only through BSDF sampling. Null boundaries do not count towards the path depth.

<figure class="diagram">
<svg aria-label="Delta tracking and next event estimation in a grid medium" class="dg" role="img" viewbox="0 0 640 235">
<rect fill="var(--accent)" fill-opacity="0.1" height="150" rx="60" stroke="var(--accent)" stroke-dasharray="5 4" width="380" x="110" y="40"></rect>
<ellipse cx="250" cy="125" fill="var(--accent)" fill-opacity="0.12" rx="110" ry="50"></ellipse>
<ellipse cx="300" cy="130" fill="var(--accent)" fill-opacity="0.15" rx="60" ry="30"></ellipse>
<text x="120" y="32">grid medium</text>
<line class="ln" x1="30" x2="336" y1="150" y2="150"></line>
<text x="30" y="142">path</text>
<line class="acc" marker-end="url(#dg-arrow-acc)" x1="340" x2="428" y1="150" y2="64"></line>
<text text-anchor="end" x="418" y="52">phase sample</text>
<line class="ln dash" marker-end="url(#dg-arrow)" style="stroke: var(--muted)" x1="340" x2="596" y1="150" y2="37"></line>
<circle cx="604" cy="33" fill="var(--warn)" r="6"></circle>
<text text-anchor="middle" x="604" y="20">light</text>
<text x="548" y="84">shadow ray</text>
<g fill="var(--muted)"><circle cx="380" cy="132.3" r="2.5"></circle><circle cx="420" cy="114.6" r="2.5"></circle><circle cx="460" cy="96.9" r="2.5"></circle></g>
<g fill="var(--page)" stroke="var(--warn)" stroke-width="1.5"><circle cx="170" cy="150" r="4"></circle><circle cx="215" cy="150" r="4"></circle><circle cx="262" cy="150" r="4"></circle><circle cx="302" cy="150" r="4"></circle></g>
<circle cx="340" cy="150" fill="var(--warn)" r="5"></circle>
<circle cx="130" cy="215" fill="var(--page)" r="4" stroke="var(--warn)" stroke-width="1.5"></circle><text x="140" y="219">null collision</text>
<circle cx="270" cy="215" fill="var(--warn)" r="5"></circle><text x="281" y="219">scattering</text>
<circle cx="390" cy="215" fill="var(--muted)" r="2.5"></circle><text x="400" y="219">ratio tracking</text>
</svg>
<figcaption>Open circles mark null collisions, where the ray continues unchanged. At a real scattering event, the phase function supplies a new direction. Ratio tracking estimates transmittance along the dashed shadow ray to the light.</figcaption>
</figure>

## Renders

<figure>
<img alt="Futaba" src="../images/ganesha_hg.jpg"/>
<figcaption>Two Ganesha scans filled with the same homogeneous medium behind glass, with Henyey–Greenstein \(g = -0.9\) (left) and \(g = 0.9\) (right), lit mostly by the area light behind them. Shadow rays stop at the glass, so light reaches the media only along paths that refract through it; inside, each path alternates distance sampling and phase function sampling. See <a href="../phase/henyey-greenstein.html">Henyey–Greenstein</a>.</figcaption>
</figure>

## Files

- `src/integrator/volpath.cuh`
- `src/medium/homogeneous.cuh`, `src/medium/grid_medium.cuh`

## API

[`VolPath`](../api/integrators.md#api-VolPath), [`Medium`](../api/media.md#api-Medium). All entries: [Integrators API](../api/integrators.md).
