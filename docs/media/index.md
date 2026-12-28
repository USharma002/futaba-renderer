# Participating media

## Description

A medium fills the space inside or outside shapes. It is described by

- the absorption coefficient \(\sigma_a\),
- the scattering coefficient \(\sigma_s\),
- a [phase function](../phase/index.md).

Media live in `Scene::media`. Shapes refer to them through their [medium interface](interfaces.md), and the [volumetric path tracer](../integrators/volpath.md) renders them.

## Models

| Page | XML | Summary |
|---|---|---|
| [Homogeneous medium](homogeneous.md) | `<medium type="homogeneous">` | The same coefficients everywhere |
| [Heterogeneous medium](heterogeneous.md) | `<medium type="heterogeneous">` | Coefficients scaled by a density grid from a NanoVDB file |
| [Medium interfaces](interfaces.md) | `interior`, `exterior` | Which medium is on each side of a shape |

## Files

- `src/medium/medium.cuh`
- `src/integrator/medium_interaction.cuh`
- `src/parser/scene_parser_media.cpp` (`parseMedium`)

## API

[`Medium`](../api/media.md#api-Medium), [`MediumType`](../api/media.md#api-MediumType), [`MediumInteraction`](../api/media.md#api-MediumInteraction), [`MediumInterface`](../api/media.md#api-MediumInterface).

All entries: [Participating media API](../api/media.md).
