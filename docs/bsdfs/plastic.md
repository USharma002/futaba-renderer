# Plastic

## Description

A smooth dielectric coat over a diffuse base. Light either reflects specularly off the coat, with probability \(F(\cos\theta_o)\), or enters it, scatters diffusely in the base and leaves again. Light inside the coat that hits the top from below is partly reflected back down, which the model sums in closed form using the coat's average internal reflectance \(\bar F_\text{int}\):

$$
f_\text{diffuse}(\omega_o, \omega_i) = \frac{1}{\pi}\,\frac{\eta_\text{ext}^2}{\eta_\text{int}^2}\,\bigl(1 - F(\cos\theta_o)\bigr)\bigl(1 - F(\cos\theta_i)\bigr)\,\frac{\rho}{1 - \bar F_\text{int}}.
$$

With `nonlinear` the base term is \(\rho / (1 - \rho\,\bar F_\text{int})\) instead, which accounts for colour becoming more saturated with each bounce. Sampling chooses the specular reflection with a probability proportional to \(F(\cos\theta_o)\) times the specular weight, and otherwise samples the cosine hemisphere.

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

[`Plastic`](../api/bsdf.md#api-BSDF-models), [`fresnelDiffuseReflectance`](../api/math.md#api-fresnelDiffuseReflectance). All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_plastic_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_plastic_ref.jpg"/>
</div>
<figcaption>Blue plastic, int_ior 1.9. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
