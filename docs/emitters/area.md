# Area lights

## Description

An area light (`area`, inside a `<shape>`) is attached to one shape instance and emits from the front side, or both sides with `two_sided`. Futaba selects an emitter \(E\) in proportion to its power, chooses one of its triangles \(T\) uniformly, then samples a point \(y\) uniformly over that triangle.

<figure class="diagram">
<svg class="dg" id="area-sampling" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 720 258" role="img" aria-label="Select one of three emissive meshes by power, one of its twenty triangles uniformly, then a point uniformly by area.">
  <style>
    #area-sampling text { font: 14px Verdana, sans-serif; fill:#1d1d1f; text-anchor:middle }
    #area-sampling .probability text { font: italic 19px Georgia, serif }
    #area-sampling .sub { font-size:13px; baseline-shift:sub }
    #area-sampling .selected { color:#458bb8; fill:#d7e9f4; stroke:#3179a6; stroke-width:1.8; stroke-linejoin:round }
    #area-sampling .mesh { color:#869ba9; fill:#f5f7f9; stroke:#56636d; stroke-width:1.3; stroke-linejoin:round }
  </style>
  <defs>
    <g id="area-emitter">
      <path d="M-29,-59 40,-55 65,9 29,59 -40,55 -65,-9 Z"/>
      <path fill="currentColor" fill-opacity="0" d="M-29,-59 -12,-45 40,-55 Z"/>
      <path fill="currentColor" fill-opacity="0" d="M-29,-59 -12,-45 -65,-9 Z"/>
      <path fill="currentColor" fill-opacity="0.11" d="M-12,-45 40,-55 47,-3 Z"/>
      <path fill="currentColor" fill-opacity="0.03" d="M-12,-45 -65,-9 -19,25 Z"/>
      <path fill="currentColor" fill-opacity="0.14" d="M-12,-45 -19,25 47,-3 Z"/>
      <path fill="currentColor" fill-opacity="0.16" d="M-40,55 -65,-9 -19,25 Z"/>
      <path fill="currentColor" fill-opacity="0.34" d="M-40,55 -19,25 29,59 Z"/>
      <path fill="currentColor" fill-opacity="0.29" d="M65,9 40,-55 47,-3 Z"/>
      <path fill="currentColor" fill-opacity="0.42" d="M65,9 29,59 47,-3 Z"/>
      <path fill="currentColor" fill-opacity="0.33" d="M-19,25 29,59 47,-3 Z"/>
    </g>
    <path id="area-face" d="M-12,-45 -19,25 47,-3 Z"/>
    <g id="area-next" fill="#58636b">
      <path d="M-20 0 H13" stroke="#58636b" stroke-width="1.6"/>
      <path d="M10 -5 L21 0 10 5 Z"/>
    </g>
  </defs>
  <rect width="720" height="258" fill="white"/>
  <text x="111" y="27">Choose an emitter</text>
  <text x="360" y="27">Choose a triangle</text>
  <text x="609" y="27">Sample a point</text>
  <g class="mesh">
    <path d="M25 59 L58 47 86 60 86 92 53 105 25 91 Z"/>
    <path fill="#e1e8ed" d="M25 59 L53 72 V105 L25 91 Z"/>
    <path fill="#c7d4dd" d="M53 72 L86 60 V92 L53 105 Z"/>
    <path fill="none" stroke-width=".85" d="M25 59 L86 60 M25 59 L53 105 86 60"/>
    <path d="M57 118 L90 146 53 179 23 145 Z"/>
    <path fill="#dce5eb" d="M57 118 L90 146 60 157 Z"/>
    <path fill="#c5d2dc" d="M23 145 L60 157 53 179 Z"/>
    <path fill="#a8bac7" d="M60 157 L90 146 53 179 Z"/>
  </g>
  <use href="#area-emitter" class="selected" transform="translate(154 113) scale(.74)"/>
  <use href="#area-next" transform="translate(237 113)"/>
  <use href="#area-emitter" class="mesh" transform="translate(360 113)"/>
  <use href="#area-face" class="selected" transform="translate(360 113)"/>
  <use href="#area-next" transform="translate(482 113)"/>
  <use href="#area-face" class="selected" transform="translate(584 134) scale(1.85)" style="stroke-width:1"/>
  <circle cx="598" cy="122" r="5" fill="#c0392b" stroke="white" stroke-width="1.5"/>
  <text x="612" y="119" style="font:italic 19px Georgia,serif">y</text>
  <g class="probability">
    <text x="88" y="222">p(E) =</text>
    <text x="148" y="206">P<tspan class="sub">E</tspan></text>
    <text x="148" y="238">Σ<tspan class="sub">j</tspan> P<tspan class="sub">j</tspan></text>
    <text x="337" y="222">p(T | E) =</text>
    <text x="400" y="206">1</text>
    <text x="400" y="238">N<tspan class="sub">tri</tspan></text>
    <text x="587" y="222">p<tspan class="sub">A</tspan>(y | T) =</text>
    <text x="659" y="206">1</text>
    <text x="659" y="238">A<tspan class="sub">tri</tspan></text>
  </g>
  <path d="M122 216 H174 M380 216 H420 M639 216 H679" stroke="#1d1d1f" stroke-width="1.2"/>
</svg>
</figure>

The first three factors give the density per unit area at \(y\), using the triangle’s world-space area. The last factor converts it to a density per unit solid angle at the shading point \(x\).

$$
p(\omega_i) = \frac{P_E}{\sum_j P_j}\cdot\frac{1}{N_\text{tri}}\cdot\frac{1}{A_\text{tri}}\cdot\frac{d^2}{|\cos\theta_y|}.
$$

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 510 222" aria-label="At point x, a patch of area dA at y subtends a small solid angle. The angle at the light is measured from its normal toward x.">
  <path d="M81 186 L287 37 H361 Z" fill="#eef5fa"/>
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

The radiance is a colour or a texture. A textured light returns \(L_e(u, v)\) at the uv of the hit, or, when sampled, at the uv interpolated with the same barycentrics as the sampled point; the density is unchanged, so sampling does not follow the texture.

A path that hits an area light adds its radiance, weighted by MIS against light sampling.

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

[`Emitter`](../api/emitters.md#api-Emitter), [`AreaEmitter`](../api/emitters.md#api-AreaEmitter), [`EmitterSample`](../api/emitters.md#api-EmitterSample), [`EmitterContext`](../api/emitters.md#api-EmitterContext). All entries: [Emitters API](../api/emitters.md).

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
