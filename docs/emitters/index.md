# Emitters

## Description

All lights share one interface, `Emitter`, a union of the light models selected by its `type`:

- `sample(ref, u, ctx)` chooses a point on the light as seen from the shading point `ref`. It returns an `EmitterSample` with the point, the direction \(\omega_i\), the distance, the solid-angle density and the emitted value.
- `eval(si, ctx)` returns the radiance leaving a point on the light that a ray has hit, towards `si.wo`.
- `pdf(ref, lightHit, ctx)` returns the solid-angle density with which `sample()` would have chosen that point.

## Models

| Type | XML | Where | Sampling |
|---|---|---|---|
| [Area light](area.md) | `area` | Inside a shape | A uniform triangle, then a uniform point on it |
| [Point light](point.md) | `point` | Top level | Delta: the single direction to the light |
| [Spot light](spot.md) | `spot` | Top level | Delta, with a falloff in angle from its axis |
| [Environment map](envmap.md) | `envmap`, `constant` | Top level, one per scene | Pixels by luminance \(\times \sin\theta\) |

## Next event estimation

The [light sampler](../lightsamplers/index.md) chooses an emitter, and the emitter samples a direction. `Scene::sampleLight` multiplies the two probabilities. `Scene::pdfLight` uses the same product when a sampled path reaches a light.

The balance heuristic combines light sampling with BSDF or phase-function sampling. Delta lights (point and spot) cannot be hit by a ray, so their samples get weight 1.

## Power

The default [power sampler](../lightsamplers/power.md) weights emitters by their estimated flux, computed by `power()` from the luminance of the emission:

| Light | Power |
|---|---|
| Area | \(\pi A L\), twice that if two-sided |
| Point | \(4\pi I\) |
| Spot | \(2\pi I\,\bigl(1 - \tfrac{1}{2}(\cos\theta_\text{beam} + \cos\theta_\text{cutoff})\bigr)\) |
| Environment | \(4\pi^2 r^2 \bar L\) |

Here \(A\) is the world-space area, \(L\) the radiance (\(\bar L\) its mean), \(I\) the intensity and \(r\) the scene radius.

## Files

- `src/emitters/emitter.cuh`
- `src/emitters/emitter_sample.cuh`
- `src/parser/emitter_builders.h`
- `src/scene/scene.cuh` (`sampleLight`, `pdfLight`, `evalLight`)

## API

[`Emitter`](../api/emitters.md#api-Emitter), [`EmitterSample`](../api/emitters.md#api-EmitterSample), [`EmitterContext`](../api/emitters.md#api-EmitterContext), [`Scene`](../api/gpu-scene.md#api-Scene).

All entries: [Emitters API](../api/emitters.md).
