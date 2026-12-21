# Uniform light sampler

## Description

Every one of the scene's \(N\) lights is equally likely:

$$
k = \lfloor N u \rfloor, \qquad p(k) = \frac{1}{N}.
$$

It needs only the number of lights. It works well when the lights contribute about equally, and is noisy when a few of many lights do most of the lighting: with \(N\) lights, one that matters is picked only once in \(N\) samples.

<figure class="diagram">
<svg class="dg" viewBox="0 0 540 204" role="img" text-anchor="middle" aria-label="Three equal intervals. A sample of 0.25 selects emitter A.">
  <use href="#dg-box" class="light-selected" transform="translate(110 55) scale(1.32)"/>
  <text x="110" y="119">A · P = 1</text>
  <use href="#dg-area-emitter" class="light-mesh" transform="translate(270 55) scale(0.74)"/>
  <text x="270" y="119">B · P = 3</text>
  <use href="#dg-gem" class="light-mesh" transform="translate(430 55) scale(1.32)"/>
  <text x="430" y="119">C · P = 2</text>
  <rect x="30" y="132" width="480" height="28" fill="var(--side)" stroke="var(--muted)"/>
  <path d="M190 132 v28 M350 132 v28" stroke="var(--muted)"/>
  <rect x="30" y="132" width="160" height="28" class="light-selected"/>
  <text x="110" y="150">A · 1/3</text>
  <text x="270" y="150">B · 1/3</text>
  <text x="430" y="150">C · 1/3</text>
  <text x="18" y="150">0</text>
  <text x="522" y="150">1</text>
  <path d="M150 182 V164" class="warn" marker-end="url(#dg-arrow-warn)"/>
  <text x="150" y="197" class="m">u = 0.25</text>
</svg>
<figcaption>Equal intervals give all three emitters the same chance. The same sample picks B with <a href="power.html">power sampling</a>.</figcaption>
</figure>

The selected [area emitter](../emitters/area.md) then samples a triangle and a point on its own mesh.

## Files

- `src/lightsamplers/uniform_sampler.cuh`

## API

[`UniformLightSampler`](../api/lightsamplers.md#api-UniformLightSampler). All entries: [Light samplers API](../api/lightsamplers.md).

## Renders

<figure>
<img alt="Zero Day with uniform light sampling" src="../images/lightsampler_uniform.jpg"/>
<figcaption>Zero Day, 283 area lights, 1 sample per pixel. The same view with <a href="power.html">power sampling</a>.</figcaption>
</figure>
