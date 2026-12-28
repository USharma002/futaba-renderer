# Path tracer

## Description

The path tracer starts at the camera and follows one path through the scene. At each hit it adds any emitted light. If a ray escapes, it adds the environment light, if present.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 218" aria-label="The camera path bounces off a diffuse floor and a glossy wall before reaching an emitter. Each bounce also samples the light.">
  <rect x="39" y="59" width="29" height="19" rx="2"/>
  <text x="53" y="48" text-anchor="middle">Camera</text>
  <path class="ln" d="M26 180 H503 V51"/>
  <path class="warn" style="stroke-width: 4" d="M226 35 H422"/>
  <text x="324" y="23" text-anchor="middle">Area light</text>
  <g class="ln" marker-end="url(#dg-arrow)">
    <path d="M68 78 L170 180"/>
    <path d="M170 180 L503 124"/>
    <path d="M503 124 L304 38"/>
  </g>
  <g class="acc dash" marker-end="url(#dg-arrow-acc)">
    <path d="M170 180 L251 38"/>
    <path d="M503 124 L399 38"/>
  </g>
  <circle cx="170" cy="180" r="3.5"/>
  <circle cx="503" cy="124" r="3.5"/>
  <text x="170" y="201" text-anchor="middle">Diffuse</text>
  <text x="512" y="128">Glossy</text>
</svg>
<figcaption>The solid path follows two BSDF samples to the emitter. With next event estimation (NEE) enabled, each non-specular bounce also sends a dashed shadow ray to a sampled point on the light. Only the solid path continues.</figcaption>
</figure>

Null surfaces and [masked](../bsdfs/mask.md) surfaces that pass the ray through (probability \(1-\alpha\)) do not count as bounces. The tracer allows up to 256 such crossings per path. Shadow rays can also pass through these surfaces.

## Multiple importance sampling

Two techniques can find the same light: a light sample aims at the emitter, and a BSDF sample may happen to hit it. The balance heuristic weights each one by its probability density for the direction:

$$
w_\text{light} = \frac{p_\text{light}}{p_\text{light} + p_\text{bsdf}}, \qquad
w_\text{bsdf} = \frac{p_\text{bsdf}}{p_\text{light} + p_\text{bsdf}}
$$

- \(p_\text{light}\) is the probability of choosing the emitter with the [light sampler](../lightsamplers/index.md), times the density of the direction on that emitter.
- \(p_\text{bsdf}\) is the density of the BSDF sample. When the path hits a light, it is the one saved at the previous vertex.

NEE uses the shading normal for the cosine term.

<figure class="diagram">
<svg aria-label="Next event estimation and BSDF sampling at a path vertex" class="dg" role="img" viewbox="0 0 640 230">
<line class="ln" x1="40" x2="600" y1="200" y2="200"></line>
<rect fill="var(--ink)" height="18" rx="2" width="28" x="48" y="62"></rect>
<text text-anchor="middle" x="62" y="52">camera</text>
<line class="ln" marker-end="url(#dg-arrow)" x1="80" x2="296" y1="80" y2="197"></line>
<line class="ln" marker-end="url(#dg-arrow)" style="stroke: var(--muted)" x1="300" x2="300" y1="200" y2="140"></line>
<text class="m" text-anchor="end" x="290" y="148">n</text>
<line stroke="var(--warn)" stroke-width="4" x1="440" x2="590" y1="40" y2="40"></line>
<text text-anchor="middle" x="515" y="27">area light</text>
<line class="acc dash" marker-end="url(#dg-arrow-acc)" x1="300" x2="478" y1="200" y2="44"></line>
<text text-anchor="end" x="390" y="100">Light sample (NEE)</text>
<line class="ln" marker-end="url(#dg-arrow)" x1="300" x2="557" y1="200" y2="44"></line>
<text x="402" y="165">BSDF sample</text>
<circle cx="300" cy="200" fill="var(--ink)" r="4"></circle>
</svg>
<figcaption>The dashed ray tests visibility to a sampled light point. The solid ray continues the path and may also hit the light. The balance heuristic weights their contributions.</figcaption>
</figure>

## Russian roulette

From `rr_depth` on, a path survives each bounce with probability

$$
q = \min\left(\frac{\max_c \beta_c}{\eta^2},\; 0.95\right)
$$

where \(\beta\) is the throughput and \(\eta\) the accumulated relative index of refraction. The throughput of a surviving path is divided by \(q\).

## Files

- `src/integrator/path.cuh`

## API

[`Path`](../api/integrators.md#api-Path), [`mis_weight`](../api/integrators.md#api-mis_weight).

All entries: [Integrators API](../api/integrators.md).

## Renders

**Cornell box.** Diffuse walls, a mirror sphere and a glass sphere under one area light: specular reflection and refraction, caustics and NEE on diffuse surfaces.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/cbox_whitted_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/cbox_whitted_ref.jpg"/>
</div>
<figcaption>Cornell box with a mirror sphere and a glass sphere. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

**Mirror box.** Every wall is a tinted mirror and both spheres are diffuse, so most light arrives after many specular bounces: deep paths, Russian roulette and the hand-over between specular and NEE vertices.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/cbox_distributed_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/cbox_distributed_ref.jpg"/>
</div>
<figcaption>Box of tinted mirrors around two diffuse spheres. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

**MIS.** Two area lights, glass objects and a Nori microfacet surface. Light sampling alone is noisy where a glossy surface reflects a large light, BSDF sampling alone where it reflects a small one.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/table_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/table_ref.jpg"/>
</div>
<figcaption>Glass objects on a glossy table under two area lights. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

**Glass dragon.** A dielectric mesh with interpolated vertex normals in a diffuse Cornell box: shading normals inside glass and the caustics it casts.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/dragon_cbox_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/dragon_cbox_ref.jpg"/>
</div>
<figcaption>Glass dragon with interpolated vertex normals in a Cornell box. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

**Chess.** 99 OBJ pieces in dielectric, rough conductor, plastic and rough plastic, all twosided, at world coordinates around 40–50, which stresses the ray offset.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/chess_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/chess_ref.jpg"/>
</div>
<figcaption>Chess set with dielectric, rough conductor, plastic and rough plastic pieces. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
