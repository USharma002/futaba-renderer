# Uniform light sampler

## Description

Every one of the scene's \(N\) lights is equally likely:

$$
k = \lfloor N u \rfloor, \qquad p(k) = \frac{1}{N}
$$

<figure class="diagram">
<svg class="dg" viewBox="0 0 540 204" role="img" text-anchor="middle" aria-label="Three equal intervals. The sample u selects emitter A.">
  <use href="#dg-box" class="light-selected" transform="translate(110 55) scale(1.32)"/>
  <text x="110" y="119">A · <tspan class="m">P<tspan dy="4" font-size="10">A</tspan><tspan dy="-4">​</tspan></tspan></text>
  <use href="#dg-area-emitter" class="light-mesh" transform="translate(270 55) scale(0.74)"/>
  <text x="270" y="119">B · <tspan class="m">P<tspan dy="4" font-size="10">B</tspan><tspan dy="-4">​</tspan></tspan></text>
  <use href="#dg-gem" class="light-mesh" transform="translate(430 55) scale(1.32)"/>
  <text x="430" y="119">C · <tspan class="m">P<tspan dy="4" font-size="10">C</tspan><tspan dy="-4">​</tspan></tspan></text>
  <rect x="30" y="132" width="480" height="28" fill="var(--side)" stroke="var(--muted)"/>
  <path d="M190 132 v28 M350 132 v28" stroke="var(--muted)"/>
  <rect x="30" y="132" width="160" height="28" class="light-selected"/>
  <text x="110" y="150" class="m">1 / N</text>
  <text x="270" y="150" class="m">1 / N</text>
  <text x="430" y="150" class="m">1 / N</text>
  <text x="18" y="150">0</text>
  <text x="522" y="150">1</text>
  <path d="M150 182 V164" class="warn" marker-end="url(#dg-arrow-warn)"/>
  <text x="150" y="197" class="m">u</text>
</svg>
<figcaption>Equal intervals give every emitter the same chance. The same \(u\) picks B with <a href="power.html">power sampling</a>.</figcaption>
</figure>

It works well when the lights contribute about equally. It is noisy when a few of many lights do most of the lighting, since each is picked only once in \(N\) samples.

The selected [area emitter](../emitters/area.md) then samples a triangle and a point on its own mesh.

## Files

- `src/lightsamplers/uniform.cuh`

## API

[`UniformLightSampler`](../api/lightsamplers.md#api-UniformLightSampler).

All entries: [Light samplers API](../api/lightsamplers.md).

## Renders

<figure>
<img alt="Zero Day with uniform light sampling" src="../images/lightsampler_uniform.jpg"/>
<figcaption>Zero Day, 283 area lights, 1 sample per pixel. The same view with <a href="power.html">power sampling</a>.</figcaption>
</figure>
