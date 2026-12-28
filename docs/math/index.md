# Core math

## Description

Small types and functions used everywhere on host and device:

- 2D and 3D vectors and points
- A 4×4 row-major matrix for transforms
- A ray segment
- Constants, colour helpers and the Fresnel equations

## Types

These have their own pages:

| Type | Summary |
|---|---|
| [Frame](frame.md) | Tangent, bitangent and normal at a surface point; local coordinates for BSDFs |
| [AABB](aabb.md) | Bounds a set of points; ray–box test |
| [Direction cone](direction-cone.md) | Bounds a set of directions |

## Files

- `src/core/types.cuh`
- `src/core/common.cuh`
- `src/core/ray.cuh`
- `src/core/aabb.cuh`
- `src/core/direction_cone.cuh`
- `src/core/cuda_check.h`
- `src/frame/frame.cuh`

## API

[`Vector3`](../api/math.md#api-Vector3), [`Point3`](../api/math.md#api-Point3), [`dot`](../api/math.md#api-dot), [`cross`](../api/math.md#api-cross), [`normalize`](../api/math.md#api-normalize), [`clamp`](../api/math.md#api-clamp), [`Matrix4f`](../api/math.md#api-Matrix4f), [`fresnel`](../api/math.md#api-fresnel), [`fresnelConductor`](../api/math.md#api-fresnelConductor), [`fresnelDiffuseReflectance`](../api/math.md#api-fresnelDiffuseReflectance), [`getLuminance`](../api/math.md#api-getLuminance), [`toSRGB`](../api/math.md#api-toSRGB), [`CosTheta`, `Cos2Theta`, `Tan2Theta`, `CosPhi`, `SinPhi`](../api/math.md#api-CosTheta-Cos2Theta-Tan2Theta-CosPhi-SinPhi), [`infinity`](../api/math.md#api-infinity), [`Ray3f`](../api/math.md#api-Ray3f), [`AABB`](../api/math.md#api-AABB), [`DirectionCone`](../api/math.md#api-DirectionCone), [`Frame`](../api/math.md#api-Frame).

All entries: [Core math API](../api/math.md).
