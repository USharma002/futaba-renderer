# Light samplers API

## *struct* futaba::**LightSampler** <span class="src">lightsamplers/light_sampler.cuh</span> { #api-LightSampler .api data-toc-label="LightSampler" }

Chooses the light for next event estimation with the sampler selected by `type`.

*field* **type** : [LightSamplerType](#api-LightSamplerType)
:   Set every frame from [RenderSettings](render.md#api-RenderSettings)

*field* **uniform** : [UniformLightSampler](#api-UniformLightSampler)
:   Selects from the emitter count alone.

*field* **power** : [PowerLightSampler](#api-PowerLightSampler)
:   Uses the cumulative power distribution built during scene upload.

**sample**(u) → [LightSample](#api-LightSample)
:   - **Parameter** `u` (float): Uniform sample
    - **Returns** → [LightSample](#api-LightSample): Chosen light

**pmf**(emitterId) → float
:   - **Parameter** `emitterId` (int): Index into Scene::emitters
    - **Returns** → float: Probability of sample() choosing that light

## *enum* futaba::**LightSamplerType** <span class="src">lightsamplers/light_sampler.cuh</span> { #api-LightSamplerType .api data-toc-label="LightSamplerType" }

- **Value** `Uniform`: [Uniform](../lightsamplers/uniform.md)
- **Value** `Power`: [Power](../lightsamplers/power.md), the default

## *struct* futaba::**LightSample** <span class="src">lightsamplers/light_sample.cuh</span> { #api-LightSample .api data-toc-label="LightSample" }

*field* **emitterId** : int
:   Index into Scene::emitters, or −1

*field* **pmf** : float
:   Probability of choosing the light; 0 if there is none to choose

## *struct* futaba::**UniformLightSampler** <span class="src">lightsamplers/uniform_sampler.cuh</span> { #api-UniformLightSampler .api data-toc-label="UniformLightSampler" }

*field* **emitter_count** : uint32_t
:   Number of emitters in the scene

**sample**(u1) → [LightSample](#api-LightSample)
:   Every light equally often

**pmf**() → float
:   - **Returns** → float: 1 / emitter_count

## *struct* futaba::**PowerLightSampler** <span class="src">lightsamplers/power_sampler.cuh</span> { #api-PowerLightSampler .api data-toc-label="PowerLightSampler" }

*field* **emitterDist** : [DiscreteDistribution1D](sampling.md#api-DiscreteDistribution1D)
:   Over the lights, weighted by Emitter::power()

**sample**(u1) → [LightSample](#api-LightSample)
:   Returns an empty sample when total power is zero. Otherwise picks a light in proportion to its power.

**pmf**(emitterId) → float
:   - **Parameter** `emitterId` (int)
    - **Returns** → float: Probability of choosing that light
