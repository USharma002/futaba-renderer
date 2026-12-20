# Point lights

## Description

A point light (`point`) emits intensity \(I\) equally in all directions from one point, set with `position` or as the origin of `to_world`. The radiance it delivers to a point at distance \(d\) is \(I/d^2\).

It is a delta light: it occupies no area, so a path can never hit it and it is reached only by next event estimation. `sample()` returns the direction to the light and \(I/d^2\) with density 1 and the `isDelta` flag, which gives it a MIS weight of 1.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `intensity` | colour | 1 | Intensity \(I\) in W/sr |
| `position` | point | origin of `to_world` | Position of the light |

## Files

- `src/emitters/point.cuh`
- `src/emitters/emitter_sample.cuh`
- `src/parser/emitter_builders.h`

## API

[`PointLightEmitter`](../api/emitters.md#api-PointLightEmitter), [`EmitterSample`](../api/emitters.md#api-EmitterSample). All entries: [Emitters API](../api/emitters.md).

## Renders

A warm light placed with `position` and a blue one placed with `to_world`, over a diffuse floor and a plastic sphere. The shadows are hard because the lights have no extent.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/point_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/point_ref.jpg"/>
</div>
<figcaption>Two point lights. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
