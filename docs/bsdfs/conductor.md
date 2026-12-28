# Conductor

## Description

A smooth metal reflects about the normal like a [mirror](mirror.md). The reflection is weighted by the Fresnel reflectance of a conductor, evaluated per colour channel:

$$
\text{weight} = s\,F_\text{cond}(\cos\theta_o;\; \eta, k)
$$

- \(s\) is the specular reflectance.
- \(\eta + ik\) is the complex index of refraction, relative to the outside medium.

Named materials give RGB values of \(\eta\) and \(k\) for common metals. `none` is a perfect reflector with \(F = 1\). The lobe is a delta.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `material` | string | `none` | Named metal: `none`, `Al`, `Au`, `Ag`, `Cu` |
| `eta`, `k` | colour | from `material` | Complex index of refraction, instead of a name |
| `specular_reflectance` | colour or texture | 1 | \(s\), a tint that is not physical but useful |
| `ext_eta` | float or name | 1.000277 | Index of the outside medium |

## Files

- `src/bsdfs/conductor.cuh`
- `src/core/common.cuh` (`fresnelConductor`)

## API

[`Conductor`](../api/bsdf.md#api-BSDF-models), [`fresnelConductor`](../api/math.md#api-fresnelConductor).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_conductor_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_conductor_ref.jpg"/>
</div>
<figcaption>Smooth copper. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
