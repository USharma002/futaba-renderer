# Mask

## Description

The `mask` wrapper cuts holes in a surface, such as a leaf cut out of a textured quad. With opacity \(\alpha\) from a constant or a texture, the surface mixes a pass-through lobe with the nested BSDF \(f\):

$$
f_\text{mask} = (1 - \alpha)\,\delta(\omega_i + \omega_o) + \alpha\,f
$$

## Sampling

At a hit on a masked surface the integrator draws a random number \(u\), as in Mitsuba:

- If \(u \ge \alpha\), the ray **passes** in the same direction, without counting a bounce.
- Otherwise it **scatters** from the nested BSDF.

The selection probability cancels in both cases, so passing leaves the throughput unchanged and scattering uses the nested BSDF's own weight:

$$
\text{pass:} \quad \frac{1 - \alpha}{1 - \alpha} = 1
\qquad\qquad
\text{scatter:} \quad \frac{\alpha\,f\,\lvert\cos\theta_i\rvert}{\alpha\,p} = \frac{f\,\lvert\cos\theta_i\rvert}{p}
$$

NEE runs only when scattering. Shadow rays make the same random choice at every masked surface, which gives a transmittance of \(1 - \alpha\) per surface on average.

!!! note

    The debug integrators and the denoiser's guide buffers treat masked surfaces as solid.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `opacity` | float or texture | 1 | \(\alpha\): probability that a ray stops at the surface; a texture is read raw |

## Files

- `src/scene/scene.cuh` (`Scene::passesThrough`)
- `src/integrator/path.cuh`
- `src/integrator/volpath.cuh`

## API

[`Scene`](../api/gpu-scene.md#api-Scene), [`Material`](../api/bsdf.md#api-Material).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_mask_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_mask_ref.jpg"/>
</div>
<figcaption>Diffuse (0.8, 0.3, 0.2) under a 12 × 12 checker of opacity 0.25 and 1. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
