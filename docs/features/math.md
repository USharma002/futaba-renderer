# Core math

## Description

Small value types used everywhere on host and device: 2D and 3D vectors and points, a 4×4 row-major matrix for transforms, a ray segment, an axis-aligned box and an orthonormal frame, plus constants, colour helpers and Fresnel equations.

## Files

- `src/core/types.cuh`
- `src/core/common.cuh`
- `src/core/ray.cuh`
- `src/core/aabb.cuh`
- `src/core/cuda_check.h`
- `src/frame/frame.cuh`

## API

[`Vector3`](../api/math.md#api-Vector3), [`Point3`](../api/math.md#api-Point3), [`dot`](../api/math.md#api-dot), [`cross`](../api/math.md#api-cross), [`normalize`](../api/math.md#api-normalize), [`clamp`](../api/math.md#api-clamp), [`lerp`](../api/math.md#api-lerp), [`Matrix4f`](../api/math.md#api-Matrix4f), [`fresnel`](../api/math.md#api-fresnel), [`fresnelConductor`](../api/math.md#api-fresnelConductor), [`fresnelDiffuseReflectance`](../api/math.md#api-fresnelDiffuseReflectance), [`getLuminance`](../api/math.md#api-getLuminance), [`toSRGB`](../api/math.md#api-toSRGB), [`coordinateSystem`](../api/math.md#api-coordinateSystem), [`sphericalDirection`](../api/math.md#api-sphericalDirection), [`CosTheta`, `Cos2Theta`, `Tan2Theta`, `CosPhi`, `SinPhi`](../api/math.md#api-CosTheta-Cos2Theta-Tan2Theta-CosPhi-SinPhi), [`infinity`](../api/math.md#api-infinity), [`Ray3f`](../api/math.md#api-Ray3f), [`AABB`](../api/math.md#api-AABB), [`Frame`](../api/math.md#api-Frame). All entries: [Core math API](../api/math.md).
