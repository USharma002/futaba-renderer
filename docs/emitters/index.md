# Emitters

## Description

All lights share one interface, `Emitter`, a union of the light models selected by its `type`, with these sampling operations:

- `sample(ref, u, ctx)` chooses a point on the light as seen from the shading point `ref` and returns an `EmitterSample`: the point, its normal, the unit direction \(\omega_i\), the distance, the density in solid angle and the emitted value.
- `eval(si, ctx)` returns the radiance leaving a point on the light that a ray has hit, towards `si.wo`.
- `pdf(ref, lightHit, ctx)` returns the solid-angle density with which `sample()` would have chosen that point, for multiple importance sampling.

For next event estimation the [light sampler](../lightsamplers/index.md) chooses an emitter. The emitter samples a direction, and `Scene::sampleLight` multiplies its conditional PDF by the probability of choosing that emitter. `Scene::pdfLight` uses the same product for MIS when a sampled path reaches a light.

The default [power sampler](../lightsamplers/power.md) weights emitters by their estimated flux. Each light computes its power with `power()` from the luminance of its emission: \(\pi A L\) for an area light (twice that if two-sided), \(4\pi I\) for a point light, \(2\pi\,(1 - \tfrac{1}{2}(\cos\theta_\text{beam} + \cos\theta_\text{cutoff}))\,I\) for a spot light and \(4\pi^2 r^2 \bar L\) for the environment, with \(A\) the world-space area and \(r\) the scene radius.

The balance heuristic combines light sampling with BSDF or phase-function sampling. Delta lights (point and spot) cannot be hit by a ray, so their samples get weight 1.

| Type | XML | Where | Sampling |
|---|---|---|---|
| [Area light](area.md) | `area` | Inside a shape | A triangle uniformly, then a point uniformly on it; constant or textured radiance |
| [Point light](point.md) | `point` | Top level | Delta: the single direction to the light |
| [Spot light](spot.md) | `spot` | Top level | Delta, with a falloff in angle from its axis |
| [Environment map](envmap.md) | `envmap`, `constant` | Top level, one per scene | Pixels by luminance × sin θ |

To add a light: write a struct with `eval`, `pdf`, `sample`, `luminance` and `power`, add it to the union and the `switch`es in `emitter.cuh`, and register a builder for its XML name in `emitterBuilders()`.

## Files

- `src/emitters/emitter.cuh`
- `src/emitters/emitter_sample.cuh`
- `src/parser/emitter_builders.h`
- `src/scene/scene.cuh` (`sampleLight`, `pdfLight`, `evalLight`)

## API

[`Emitter`](../api/emitters.md#api-Emitter), [`EmitterSample`](../api/emitters.md#api-EmitterSample), [`EmitterContext`](../api/emitters.md#api-EmitterContext), [`Scene`](../api/gpu-scene.md#api-Scene). All entries: [Emitters API](../api/emitters.md).
