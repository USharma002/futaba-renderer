# Mask

## Description

The `mask` wrapper cuts holes in a surface, such as a leaf cut out of a textured quad. With opacity \(\alpha\) from a constant or a texture, the surface is a mixture of a pass-through lobe and the nested BSDF \(f\):

$$
f_\text{mask} = (1 - \alpha)\,\delta(\omega_i + \omega_o) + \alpha\,f.
$$

The integrator samples it like Mitsuba: at a hit on a masked surface it draws \(u\), and if \(u \ge \alpha\) the ray continues in the same direction without counting a bounce; otherwise the nested BSDF scatters. The selection probability cancels in both branches,

$$
\text{pass}: \frac{(1 - \alpha)\cdot 1}{1 - \alpha} = 1, \qquad \text{scatter}: \frac{\alpha\,f\,|\cos\theta_i|}{\alpha\,p} = \frac{f\,|\cos\theta_i|}{p},
$$

so the throughput is unchanged when passing and the nested BSDF's own weight applies when scattering. NEE runs only on the scatter branch and uses \(f\), so its expected value is \(\alpha f\). Shadow rays make the same choice at every masked surface they meet, which gives a transmittance of \(1 - \alpha\) per surface on average. Null surfaces take the pass branch always.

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

[`Scene`](../api/gpu-scene.md#api-Scene), [`Material`](../api/bsdf.md#api-Material). All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_mask_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_mask_ref.jpg"/>
</div>
<figcaption>Diffuse (0.8, 0.3, 0.2) under a 12 × 12 checker of opacity 0.25 and 1. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
