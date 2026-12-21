# Light samplers

## Description

Next event estimation sends one shadow ray per vertex, so the scene has to pick one of its lights first. A light sampler makes that choice. `Scene::sampleLight` asks it for a light \(k\) and then asks the light for a direction \(\omega_i\), so the joint density of the light and direction is the product of the two:

$$
p(k, \omega_i) = p(k)\; p(\omega_i \mid k).
$$

Every sampler gives the same image in the limit, as long as it can pick every light that contributes. They differ in noise: a sampler that often picks lights that matter little needs more samples.

`LightSampler` holds all the samplers and calls the one selected by its `type`. Samplers expose two functions:

- `sample(u)` picks a light and returns a `LightSample`: its index and the probability \(p(k)\) of picking it,
- `pmf(emitterId)` returns that probability for a given light, for multiple importance sampling when a direction sampled by the BSDF or phase function reaches it.

A sampler only chooses the light. The point on it is chosen by the light itself; see [Emitters](../emitters/index.md).

The viewer's Render Settings dialog switches between the samplers. Offline renders use power.

To add a sampler: write a struct with `sample` and `pmf`, add it to `LightSampler` and `LightSamplerType` with a `case` in each `switch`, fill it in `LoadedScene::upload()`, and add its name to the list in `settings_panel.cpp`, in the same order as the enum.

## Files

- `src/lightsamplers/light_sampler.cuh`
- `src/lightsamplers/light_sample.cuh`
- `src/scene/scene.cuh` (`sampleLight`, `pdfLight`)
- `src/scene/scene_upload.cpp`

## API

[`LightSampler`](../api/lightsamplers.md#api-LightSampler), [`LightSample`](../api/lightsamplers.md#api-LightSample), [`LightSamplerType`](../api/lightsamplers.md#api-LightSamplerType), [`Scene`](../api/gpu-scene.md#api-Scene). All entries: [Light samplers API](../api/lightsamplers.md).

## Samplers

| Sampler | Probability of light \(k\) | Summary |
|---|---|---|
| [Uniform](uniform.md) | \(1 / N\) | Every light equally often |
| [Power](power.md) | \(P_k / \sum_j P_j\) | Bright lights more often; the default |

## Renders

Zero Day by Beeple, from the [pbrt-v4 scenes](https://github.com/mmp/pbrt-v4-scenes), has 283 area lights of very different power. Uniform sampling spends most shadow rays on lights that add little; power sampling sends them to the few that light the room:

<figure>
<div class="compare">
<img alt="Uniform" src="../images/lightsampler_uniform.jpg"/>
<img alt="Power" src="../images/lightsampler_power.jpg"/>
</div>
<figcaption>Zero Day at 1 sample per pixel. Left: uniform, right: power.</figcaption>
</figure>
