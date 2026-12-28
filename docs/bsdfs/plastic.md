# Plastic

## Description

A smooth dielectric coat over a diffuse base. Light either reflects off the coat, a delta lobe weighted by \(F(\cos\theta_o)\), or enters it, scatters in the base and leaves again.

Some of the light inside is reflected back down by the coat. The model sums these bounces in closed form, using the coat's average internal reflectance \(\bar F_\text{int}\):

$$
f_\text{diffuse} = \frac{1}{\pi}
\left(\frac{\eta_\text{ext}}{\eta_\text{int}}\right)^{\!2}
\bigl(1 - F(\cos\theta_o)\bigr)\,\bigl(1 - F(\cos\theta_i)\bigr)\,
\frac{\rho}{1 - \bar F_\text{int}}
$$

With `nonlinear`, colours become more saturated with each bounce, and the last factor is instead

$$
\frac{\rho}{1 - \rho\,\bar F_\text{int}}
$$

## Sampling

The specular reflection is chosen with a probability that grows with \(F(\cos\theta_o)\) and the specular reflectance. Otherwise \(\omega_i\) comes from the cosine hemisphere.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `diffuse_reflectance` | colour or texture | 0.5 | \(\rho\) of the base |
| `specular_reflectance` | colour or texture | 1 | Tint of the coat's reflection |
| `int_ior`, `ext_ior` | float or name | 1.49, 1.000277 | Indices of the coat and the outside |
| `nonlinear` | boolean | false | Account for repeated internal scattering in the colour |

## Files

- `src/bsdfs/plastic.cuh`

## API

[`Plastic`](../api/bsdf.md#api-BSDF-models), [`fresnelDiffuseReflectance`](../api/math.md#api-fresnelDiffuseReflectance).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_plastic_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_plastic_ref.jpg"/>
</div>
<figcaption>Blue plastic, int_ior 1.9. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
