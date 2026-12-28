# Environment maps

## Description

An environment map (`envmap`) is a latitude-longitude image at infinity, oriented by `to_world` and multiplied by `scale`. Rays that escape the scene evaluate it, weighted by MIS against light sampling.

A `constant` emitter is the same light over a 1×1 white texel, with its `radiance` stored as the scale.

## Sampling

Pixels are picked with a [`DiscreteDistribution2D`](../sampling/distributions.md), weighted by luminance times \(\sin\theta\) so that rows near the poles are not oversampled:

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 550 232" aria-label="Equal cells in a latitude-longitude map cover a smaller patch near the pole than at the equator.">
  <g class="label" text-anchor="middle">
    <text x="149" y="19">Environment map</text>
    <text x="425" y="19">Directions on the sphere</text>
  </g>
  <rect class="hdr" x="21" y="65" width="256" height="128"/>
  <path fill="var(--accent)" d="M149 65 h16 v16 h-16 Z M149 113 h16 v16 h-16 Z"/>
  <path class="thin" d="M21 81 H277 M21 97 H277 M21 113 H277 M21 145 H277 M21 161 H277 M21 177 H277
    M37 65 V193 M53 65 V193 M69 65 V193 M85 65 V193 M101 65 V193 M117 65 V193 M133 65 V193 M149 65 V193
    M165 65 V193 M181 65 V193 M197 65 V193 M213 65 V193 M229 65 V193 M245 65 V193 M261 65 V193"/>
  <path class="ln dash" d="M21 129 H277"/>
  <text x="21" y="54">North pole</text>
  <text x="21" y="212">South pole</text>
  <circle class="hdr" cx="425" cy="129" r="90"/>
  <path class="thin" d="M425 39 V219 M390.56 45.85 H459.44 M361.36 65.36 H488.64 M341.85 94.56 H508.15
    M341.85 163.44 H508.15 M361.36 192.64 H488.64 M390.56 212.15 H459.44"/>
  <ellipse class="thin" cx="425" cy="129" rx="34.44" ry="90"/>
  <ellipse class="thin" cx="425" cy="129" rx="63.64" ry="90"/>
  <ellipse class="thin" cx="425" cy="129" rx="83.15" ry="90"/>
  <path fill="var(--accent)" d="M425 39 A34.44 90 0 0 1 438.18 45.85 H425 Z M425 94.56 H456.82 A34.44 90 0 0 1 459.44 129 H425 Z"/>
  <path class="ln dash" d="M335 129 H515"/>
  <text text-anchor="middle" x="306" y="133">Equator</text>
</svg>
<figcaption>The blue cells have equal area in the image. On the sphere, meridians converge at the poles. For equal luminance, the sampler gives the polar cell less weight through the \(\sin\theta\) factor.</figcaption>
</figure>

The density in the image is then converted to solid angle:

$$
p(\omega) = \frac{p(u, v)}{2\pi^2 \sin\theta}
$$

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `filename` | string |  | `envmap`: latitude-longitude image |
| `scale` | float | 1 | `envmap`: multiplies the image |
| `radiance` | float or colour | 1 | `constant`: radiance from every direction |

## Files

- `src/emitters/envmap.cuh`
- `src/sampler/distribution.cuh`
- `src/parser/emitter_builders.h`

## API

[`EnvmapEmitter`](../api/emitters.md#api-EnvmapEmitter), [`DiscreteDistribution2D`](../api/sampling.md#api-DiscreteDistribution2D).

All entries: [Emitters API](../api/emitters.md).

## Renders

**Image environment.** The environment map is the only light. Diffuse, rough gold, mirror and glass spheres on a diffuse floor; the mirror and glass show the image itself, the rough gold a blurred version of it, and the soft shadows come from the bright parts of the sky.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/envmap_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/envmap_ref.jpg"/>
</div>
<figcaption>Four spheres lit only by an environment map. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

**Constant sky.** A spaceship of rough and smooth conductors, glass and emissive panels, lit by a constant sky and area lights. Most of the light reaches the ground from the sky, through rays that escape and through environment samples.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/spaceship_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/spaceship_ref.jpg"/>
</div>
<figcaption>Spaceship under a constant sky. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
