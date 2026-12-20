# Null

## Description

A surface that does not interact with light: every ray continues in the same direction, \(\omega_i = -\omega_o\), with weight 1. It marks the boundary of a [participating medium](../media/index.md) whose index of refraction matches the outside, such as smoke or fog, where a path enters or leaves the medium. The lobe is a delta, and the path does not count the crossing as a bounce.

## Files

- `src/bsdfs/null_bsdf.cuh`

## API

[`NullBSDF`](../api/bsdf.md#api-BSDF-models). All entries: [BSDFs API](../api/bsdf.md).
