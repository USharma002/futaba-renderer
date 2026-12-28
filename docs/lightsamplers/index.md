# Light samplers

## Description

Next event estimation sends one shadow ray per vertex, so the scene has to pick one of its lights first. A light sampler makes that choice.

`Scene::sampleLight` asks it for a light \(k\), then asks the light for a direction \(\omega_i\). The joint density is the product of the two:

$$
p(k, \omega_i) = p(k)\; p(\omega_i \mid k)
$$

Every sampler gives the same image in the limit, as long as it can pick every light that contributes. They differ in noise: a sampler that often picks lights that matter little needs more samples.

`LightSampler` holds all the samplers and calls the one selected by its `type`. Samplers expose two functions:

- `sample(ref, n, u)` picks a light for the shading point `ref` with normal `n` and returns a `LightSample`: its index and the probability \(p(k)\) of picking it. Inside a medium `n` is zero.
- `pmf(ref, n, emitterId, triangleId)` returns that probability for a given light. MIS needs it when a direction sampled by the BSDF or phase function reaches the light.

Uniform and power ignore the shading point and its normal, and only choose the light. The BVH also chooses the triangle of an area light. The point is chosen by the light itself; see [Emitters](../emitters/index.md).

## Samplers

| Sampler | Probability of light \(k\) | Summary |
|---|---|---|
| [Uniform](uniform.md) | \(1 / N\) | Every light equally often |
| [Power](power.md) | \(P_k / \sum_j P_j\) | Bright lights more often; the default |
| [BVH](bvh.md) | Product of the choices down a tree | Lights that matter at the shading point more often |

## Choosing a sampler

The viewer's Render Settings dialog switches between the samplers. Offline renders use power unless `--light-sampler` says otherwise.

## Files

- `src/lightsamplers/light_sampler.cuh`
- `src/lightsamplers/light_sample.cuh`
- `src/scene/scene.cuh` (`sampleLight`, `pdfLight`)
- `src/scene/scene_upload.cpp`

## API

[`LightSampler`](../api/lightsamplers.md#api-LightSampler), [`LightSample`](../api/lightsamplers.md#api-LightSample), [`LightSamplerType`](../api/lightsamplers.md#api-LightSamplerType), [`Scene`](../api/gpu-scene.md#api-Scene).

All entries: [Light samplers API](../api/lightsamplers.md).

## Renders

Zero Day by Beeple, from the [pbrt-v4 scenes](https://github.com/mmp/pbrt-v4-scenes), has 283 area lights of very different power. Uniform sampling spends most shadow rays on lights that add little; power sampling sends them to the few that light the room. The BVH also accounts for distance and orientation, so fewer pixels stay black:

<figure>
<div class="compare">
<img alt="Uniform" src="../images/lightsampler_uniform_4spp.jpg"/>
<img alt="Power" src="../images/lightsampler_power_4spp.jpg"/>
<img alt="BVH" src="../images/lightsampler_bvh_4spp.jpg"/>
</div>
<figcaption>Zero Day at 4 samples per pixel. Top left: uniform, top right: power, bottom: BVH.</figcaption>
</figure>
