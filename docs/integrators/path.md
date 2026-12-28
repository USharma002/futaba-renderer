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

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 286" aria-label="Two overlapping directional densities and their balance weights. Both weights are one half where the densities match.">
  <path class="thin dash" d="M276 20 V246 M96 201 H456"/>
  <path class="ln" d="M96 16 V114 H456 M96 156 V246 H456"/>
  <text x="12" y="69">Density</text>
  <text x="12" y="205">Weight</text>
  <g text-anchor="end">
    <text x="88" y="160">1</text>
    <text x="88" y="205">½</text>
    <text x="88" y="250">0</text>
  </g>
  <path class="acc" d="M96 90.1 C108 83.7 120 75.6 132 67.0 C144 58.4 156 49.4 168 42.2 C180 35.0 192 29.9 204 28.4 C216 27.0 228 29.3 240 34.6 C252 39.9 264 48.0 276 56.6 C288 65.2 300 74.2 312 81.7 C324 89.3 336 95.4 348 99.9 C360 104.3 372 107.2 384 109.2 C396 111.1 408 112.1 420 112.7 C432 113.3 444 113.6 456 113.7"/>
  <path class="ln" d="M96 113.7 C108 113.6 120 113.3 132 112.7 C144 112.1 156 111.1 168 109.2 C180 107.2 192 104.3 204 99.9 C216 95.4 228 89.3 240 81.7 C252 74.2 264 65.2 276 56.6 C288 48.0 300 39.9 312 34.6 C324 29.3 336 27.0 348 28.4 C360 29.9 372 35.0 384 42.2 C396 49.4 408 58.4 420 67.0 C432 75.6 444 83.7 456 90.1"/>
  <path class="acc" d="M96 157.0 C108 157.3 120 157.7 132 158.4 C144 159.1 156 160.1 168 161.7 C180 163.3 192 165.5 204 168.8 C216 172.1 228 176.5 240 182.0 C252 187.6 264 194.3 276 201.0 C288 207.7 300 214.4 312 220.0 C324 225.5 336 229.9 348 233.2 C360 236.5 372 238.7 384 240.3 C396 241.9 408 242.9 420 243.6 C432 244.3 444 244.7 456 245.0"/>
  <path class="ln" d="M96 245.0 C108 244.7 120 244.3 132 243.6 C144 242.9 156 241.9 168 240.3 C180 238.7 192 236.5 204 233.2 C216 229.9 228 225.5 240 220.0 C252 214.4 264 207.7 276 201.0 C288 194.3 300 187.6 312 182.0 C324 176.5 336 172.1 348 168.8 C360 165.5 372 163.3 384 161.7 C396 160.1 408 159.1 420 158.4 C432 157.7 444 157.3 456 157.0"/>
  <path class="acc" d="M469 46 H490"/>
  <path class="ln" d="M469 72 H490"/>
  <text x="498" y="50">Light</text>
  <text x="498" y="76">BSDF</text>
  <circle cx="276" cy="201" r="3.5"/>
  <text text-anchor="middle" x="276" y="272">Sample direction</text>
</svg>
<figcaption>For any one direction, the technique with the higher probability density gets more weight. Where the two densities match, each gets half. These example curves show a slice through the directional distributions.</figcaption>
</figure>

## Russian roulette

From `rr_depth` on, a path survives each bounce with probability

$$
q = \min\left(\frac{\max_c \beta_c}{\eta^2},\; 0.95\right)
$$

where \(\beta\) is the throughput and \(\eta\) the accumulated relative index of refraction. The throughput of a surviving path is divided by \(q\).

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 158" aria-label="With a survival probability of one quarter, a path either stops or continues with four times its previous throughput.">
  <path class="ln" d="M33 79 H181" marker-end="url(#dg-arrow)"/>
  <text x="108" y="63" text-anchor="middle">Throughput β</text>
  <circle cx="185" cy="79" r="3.5"/>
  <path class="acc" d="M185 79 L263 35 H406" marker-end="url(#dg-arrow-acc)"/>
  <path class="ln dash" d="M185 79 L263 123 H402"/>
  <path class="ln" d="M397 117 l12 12 M409 117 l-12 12"/>
  <g text-anchor="middle">
    <text x="330" y="24">25% survive</text>
    <text x="330" y="111">75% stop</text>
  </g>
  <text x="424" y="40">Continue with 4β</text>
  <text x="424" y="128">End path</text>
</svg>
<figcaption>For a survival probability of ¼, a surviving path carries four times the throughput. This preserves the expected contribution of future bounces. Light already accumulated is kept in either case.</figcaption>
</figure>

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
