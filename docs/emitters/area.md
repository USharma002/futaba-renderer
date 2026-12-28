# Area lights

## Description

An area light (`area` inside a `<shape>`) emits from the front of one mesh instance, or from both sides with `two_sided`. The radiance is a colour or a texture.

A path that hits an area light adds its radiance, weighted by MIS against light sampling.

## Sampling

Once the [light sampler](../lightsamplers/index.md) has chosen the emitter \(E\), `AreaEmitter::sample` picks one of its triangles uniformly, then a point \(y\) uniformly on that triangle. The [BVH light sampler](../lightsamplers/bvh.md) chooses the triangle too, so only the point is left to sample.

<figure class="diagram">
<svg class="dg" viewBox="0 0 720 244" role="img" aria-label="LightSampler chooses one of three emissive meshes. AreaEmitter selects a triangle uniformly on that mesh and samples a point y uniformly over its area." text-anchor="middle">
  <text x="111" y="27">LightSampler chooses a mesh</text>
  <text x="360" y="27">Choose a triangle</text>
  <text x="609" y="27">Sample a point</text>
  <use href="#dg-box" class="light-mesh" transform="translate(55 76)"/>
  <use href="#dg-gem" class="light-mesh" transform="translate(56 148)"/>
  <use href="#dg-area-emitter" class="light-selected" transform="translate(154 113) scale(.74)"/>
  <path class="ln" d="M217 113 H257" marker-end="url(#dg-arrow)"/>
  <use href="#dg-area-emitter" class="light-mesh" transform="translate(360 113)"/>
  <use href="#dg-area-face" class="light-selected" transform="translate(360 113)"/>
  <path class="ln" d="M462 113 H502" marker-end="url(#dg-arrow)"/>
  <use href="#dg-area-face" class="light-selected" transform="translate(584 134) scale(1.85)" style="stroke-width:1"/>
  <circle cx="598" cy="122" r="5" fill="var(--warn)" stroke="var(--page)" stroke-width="1.5"/>
  <text x="612" y="119" class="m">y</text>
  <text class="m" x="111" y="220">p(E)</text>
  <text class="m" x="360" y="220">p(T | E) = 1 / N<tspan baseline-shift="sub" font-size="11">tri</tspan></text>
  <text class="m" x="609" y="220">p<tspan baseline-shift="sub" font-size="11">A</tspan>(y | T) = 1 / A<tspan baseline-shift="sub" font-size="11">tri</tspan></text>
</svg>
</figure>

The fractional part of \(u_x N_\text{tri}\) is reused, together with \(u_y\), to place the point.

## Density

Seen from the shading point \(x\), the density per unit solid angle is

$$
p(\omega_i \mid E) = \frac{1}{N_\text{tri}} \cdot \frac{1}{A_\text{tri}} \cdot \frac{d^2}{\lvert\cos\theta_y\rvert}
$$

- \(1 / N_\text{tri}\) is the probability of picking the triangle. It is left out with the BVH light sampler, whose \(p(E)\) already includes the triangle.
- \(1 / A_\text{tri}\) is the density of the point on it, with \(A_\text{tri}\) the world-space area.
- \(d^2 / \lvert\cos\theta_y\rvert\) converts from area to solid angle, with \(d\) the distance to \(y\).

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 510 222" aria-label="At point x, a patch of area dA at y subtends a small solid angle. The angle at the light is measured from its normal toward x.">
  <path d="M81 186 L287 37 H361 Z" fill="var(--note)"/>
  <path class="ln" d="M18 186 H196 M206 37 H485"/>
  <path class="warn" style="stroke-width: 5" d="M287 37 H361"/>
  <path class="thin" d="M287 37 L81 186 L361 37"/>
  <path class="acc" d="M81 186 L324 37" marker-end="url(#dg-arrow-acc)"/>
  <path class="ln" d="M324 37 V139" marker-end="url(#dg-arrow)"/>
  <path class="ln" d="M324 79 A42 42 0 0 1 288.2 59 M146.6 138.5 A81 81 0 0 1 152.5 148"/>
  <circle cx="81" cy="186" r="3"/>
  <circle cx="324" cy="37" r="3"/>
  <text class="m" x="76" y="205">x</text>
  <text class="m" x="329" y="28">y</text>
  <text class="m" x="291" y="22">dA</text>
  <text class="m" x="286" y="96">θᵧ</text>
  <text class="m" x="334" y="139">nᵧ</text>
  <text class="m" x="196" y="92">d</text>
  <text class="m" x="159" y="162">dω</text>
  <text x="377" y="26">Area light</text>
</svg>
<figcaption>From \(x\), the patch covers a solid angle \(d\omega = |\cos\theta_y|\,dA/d^2\). Moving the patch farther away or turning it edge-on shrinks that angle. The density per unit solid angle increases by the inverse factor.</figcaption>
</figure>

With the uniform and power samplers every triangle is equally likely, so smaller ones have a higher density per unit area. `Scene::sampleLight` and `Scene::pdfLight` multiply this density by the probability \(p(E)\) of choosing the emitter.

## Textured lights

A textured light returns \(L_e(u, v)\) at the uv of the hit or of the sampled point. The density is unchanged, so sampling does not follow the texture.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `radiance` | colour or texture | 0 | Emitted radiance \(L_e\) |
| `two_sided` | boolean | false | Emit from both sides of the surface |

## Files

- `src/emitters/emitter.cuh`
- `src/emitters/area.cuh`
- `src/emitters/emitter_sample.cuh`
- `src/parser/emitter_builders.h`

## API

[`Emitter`](../api/emitters.md#api-Emitter), [`AreaEmitter`](../api/emitters.md#api-AreaEmitter), [`EmitterSample`](../api/emitters.md#api-EmitterSample), [`EmitterContext`](../api/emitters.md#api-EmitterContext).

All entries: [Emitters API](../api/emitters.md).

## Renders

**Several lights.** A large dim panel above, a small bright warm square on the left, a tilted blue panel on the right and an emitting sphere, over a diffuse, a rough metal and a plastic sphere. Next event estimation picks one of the four lights per vertex.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/lights_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/lights_ref.jpg"/>
</div>
<figcaption>Four area lights of different size, colour and shape. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

**Textured area light.** A rectangle whose radiance is an image. Seen directly it shows the image; on the floor and sphere its colours mix according to where each part of the image is.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/textured_area_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/textured_area_ref.jpg"/>
</div>
<figcaption>Area light with a bitmap radiance. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
