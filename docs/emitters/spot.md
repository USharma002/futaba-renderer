# Spot lights

## Description

A spot light (`spot`) is a [point light](point.md) restricted to a cone. It sits at the origin of `to_world` and points along its \(+z\) axis, so it is usually placed with `lookat`. The intensity is scaled by a falloff in the angle \(\theta\) between the axis and the direction to the shaded point, linear in angle as in Mitsuba 3:

$$
f(\theta) = \begin{cases} 1 & \theta \le \theta_\text{beam} \\ \dfrac{\theta_\text{cutoff} - \theta}{\theta_\text{cutoff} - \theta_\text{beam}} & \theta_\text{beam} < \theta < \theta_\text{cutoff} \\ 0 & \theta \ge \theta_\text{cutoff}\end{cases}
$$

and the delivered radiance is \(I\,f(\theta)/d^2\). `cutoff_angle` (default 20°) and `beam_width` (default ¾ of the cutoff, at most the cutoff) are half-angles in degrees, measured from the axis. Like a point light it is a delta light, sampled only by next event estimation.

<figure class="diagram">
<svg aria-label="Spot light cone and falloff" class="dg" role="img" viewbox="0 0 640 270">
<path d="M70,135 L323.8,16.7 A280,280 0 0 1 323.8,253.3 Z" fill="var(--accent)" fill-opacity="0.12"></path>
<path d="M70,135 L340.5,62.5 A280,280 0 0 1 340.5,207.5 Z" fill="var(--accent)" fill-opacity="0.3"></path>
<line class="ln dash" marker-end="url(#dg-arrow)" x1="70" x2="390" y1="135" y2="135"></line>
<text class="m" x="396" y="139">+z</text>
<path class="ln" d="M160,135 A90,90 0 0 0 156.9,111.7"></path>
<text class="m" x="166" y="120">θ<tspan baseline-shift="sub" font-size="11">beam</tspan></text>
<path class="ln" d="M210,135 A140,140 0 0 1 196.9,194.2"></path>
<text class="m" x="208" y="180">θ<tspan baseline-shift="sub" font-size="11">cutoff</tspan></text>
<circle cx="70" cy="135" fill="var(--ink)" r="5"></circle>
<line class="ln" marker-end="url(#dg-arrow)" x1="440" x2="622" y1="210" y2="210"></line>
<line class="ln" marker-end="url(#dg-arrow)" x1="440" x2="440" y1="210" y2="58"></line>
<line class="thin dash" x1="522.5" x2="522.5" y1="90" y2="210"></line>
<line class="thin dash" x1="440" x2="522.5" y1="90" y2="90"></line>
<polyline class="acc" points="440,90 522.5,90 577.5,210 612,210" style="stroke-width: 2.5"></polyline>
<text text-anchor="end" x="432" y="94">1</text>
<text class="m" x="450" y="70">f(θ)</text>
<text class="m" x="626" y="230">θ</text>
<text class="m" text-anchor="middle" x="522.5" y="230">θ<tspan baseline-shift="sub" font-size="11">beam</tspan></text>
<text class="m" text-anchor="middle" x="577.5" y="250">θ<tspan baseline-shift="sub" font-size="11">cutoff</tspan></text>
</svg>
<figcaption>Full intensity inside \(\theta_\text{beam}\), a linear ramp in angle out to \(\theta_\text{cutoff}\), and no light beyond it.</figcaption>
</figure>

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `intensity` | colour | 1 | Intensity \(I\) along the axis, in W/sr |
| `cutoff_angle` | float | 20 | Half-angle of the cone, in degrees |
| `beam_width` | float | ¾ of `cutoff_angle` | Half-angle of the full-intensity core, in degrees |

## Files

- `src/emitters/spotlight.cuh`
- `src/emitters/emitter_sample.cuh`
- `src/parser/emitter_builders.h`

## API

[`SpotLightEmitter`](../api/emitters.md#api-SpotLightEmitter), [`EmitterSample`](../api/emitters.md#api-EmitterSample). All entries: [Emitters API](../api/emitters.md).

## Renders

A warm spot pointing down with the default angles, and a blue spot aimed at the sphere with a 35° cutoff and a 15° beam, whose soft edge falls on the floor.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/spot_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/spot_ref.jpg"/>
</div>
<figcaption>Two spot lights with different cone angles. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
