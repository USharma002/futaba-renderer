# Power light sampler

## Description

A light is picked in proportion to the power \(P_k\) it emits:

$$
p(k) = \frac{P_k}{\sum_j P_j}
$$

Each light computes its power with `power()`; the formulas are on the [emitters page](../emitters/index.md#power).

When the scene is uploaded, the powers are summed into a cumulative table. `sample(u)` finds the light whose interval contains \(u\) by binary search:

<figure class="diagram">
<svg class="dg" viewBox="0 0 540 204" role="img" text-anchor="middle" aria-label="Intervals proportional to powers 1, 3 and 2. A sample of 0.25 selects emitter B.">
  <use href="#dg-box" class="light-mesh" transform="translate(110 55) scale(1.32)"/>
  <text x="110" y="119">A · P = 1</text>
  <use href="#dg-area-emitter" class="light-selected" transform="translate(270 55) scale(0.74)"/>
  <text x="270" y="119">B · P = 3</text>
  <use href="#dg-gem" class="light-mesh" transform="translate(430 55) scale(1.32)"/>
  <text x="430" y="119">C · P = 2</text>
  <rect x="30" y="132" width="480" height="28" fill="var(--side)" stroke="var(--muted)"/>
  <path d="M110 132 v28 M350 132 v28" stroke="var(--muted)"/>
  <rect x="110" y="132" width="240" height="28" class="light-selected"/>
  <text x="70" y="150">A · 1/6</text>
  <text x="230" y="150">B · 3/6</text>
  <text x="430" y="150">C · 2/6</text>
  <text x="18" y="150">0</text>
  <text x="522" y="150">1</text>
  <path d="M150 182 V164" class="warn" marker-end="url(#dg-arrow-warn)"/>
  <text x="150" y="197" class="m">u = 0.25</text>
</svg>
<figcaption>B has half the total power, so its interval covers half the range. The same sample picks A with <a href="uniform.html">uniform sampling</a>.</figcaption>
</figure>

The selected [area emitter](../emitters/area.md) then samples a triangle and a point on its own mesh. If the total power is zero, the sampler returns no light.

## Limits

Power says how much light leaves an emitter, not how much arrives at the shading point. The choice ignores distance, orientation and occlusion. A strong light in another room is still picked often, and a weak light right next to a surface rarely. The [BVH sampler](bvh.md) takes distance and orientation into account.

## Files

- `src/lightsamplers/power.cuh`
- `src/sampler/distribution.cuh` (`DiscreteDistribution1D`)
- `src/scene/scene_upload.cpp` (`uploadEmitterDistribution`)

## API

[`PowerLightSampler`](../api/lightsamplers.md#api-PowerLightSampler), [`DiscreteDistribution1D`](../api/sampling.md#api-DiscreteDistribution1D).

All entries: [Light samplers API](../api/lightsamplers.md).

## Renders

<figure>
<img alt="Zero Day with power light sampling" src="../images/lightsampler_power.jpg"/>
<figcaption>Zero Day, 283 area lights, 1 sample per pixel. The same view with <a href="uniform.html">uniform sampling</a>.</figcaption>
</figure>
