# Participating media API

## *struct* futaba::**Medium** <span class="src">medium/medium.cuh</span> { #api-Medium .api data-toc-label="Medium" }

A participating medium, stored in Scene::media; `type` selects the model inside each call.

*field* **type** : [MediumType](#api-MediumType)
:   

*field* **sigma_a, sigma_s** : [Color3f](math.md#api-Vector3)
:   Absorption and scattering; per unit density for a grid medium

*field* **phase** : [PhaseFunction](#api-PhaseFunction)
:   

*field* **grid, majorants, emission** : [DensityGrid](#api-DensityGrid), [MajorantGrid](#api-MajorantGrid), [BlackbodyEmission](#api-BlackbodyEmission)
:   Grid media only

**sample**(ray, tMax, sampler, mi, weight, emitted) → bool
:   True with the first real scattering point in mi before tMax; weight is the throughput factor and emitted the light emitted along the way

**transmittance**(ray, tMax, sampler) → [Color3f](math.md#api-Vector3)
:   Transmittance over [0, tMax]

## *enum* futaba::**MediumType** <span class="src">medium/medium.cuh</span> { #api-MediumType .api data-toc-label="MediumType" }

Which model a [Medium](#api-Medium) creates.

- **Value** `MEDIUM_ID_HOMOGENEOUS`: [Homogeneous medium](../media/homogeneous.md)
- **Value** `MEDIUM_ID_GRID`: [Heterogeneous medium](../media/heterogeneous.md)

## *struct* futaba::**MediumInteraction** <span class="src">integrator/medium_interaction.cuh</span> { #api-MediumInteraction .api data-toc-label="MediumInteraction" }

A real scattering point in a medium.

*field* **t** : float
:   Distance along the ray

*field* **p** : [Point3f](math.md#api-Point3)
:   

*field* **wo** : [Vector3f](math.md#api-Vector3)
:   Direction back along the ray

*field* **phase** : [PhaseFunction](#api-PhaseFunction)
:   

## *struct* futaba::**HomogeneousMedium** <span class="src">medium/homogeneous.cuh</span> { #api-HomogeneousMedium .api data-toc-label="HomogeneousMedium" }

Constant coefficients; distances are sampled with one colour channel. See [Homogeneous medium](../media/homogeneous.md).

**transmittance**(t) → [Color3f](math.md#api-Vector3)
:   \(e^{-\sigma_t t}\) per channel

## *struct* futaba::**GridMedium** <span class="src">medium/grid_medium.cuh</span> { #api-GridMedium .api data-toc-label="GridMedium" }

Coefficients scaled by a density grid; delta tracking and ratio tracking over the majorant grid. See [Heterogeneous medium](../media/heterogeneous.md).

## *struct* futaba::**DensityGrid** <span class="src">medium/density_grid.cuh</span> { #api-DensityGrid .api data-toc-label="DensityGrid" }

A voxel grid; in grid space it fills [0, resolution] with voxel centres at +0.5.

*field* **offset** : uint32_t
:   First voxel in LoadedScene::densities

*field* **resolution** : [Vector3i](math.md#api-Vector3)
:   

*field* **worldToGrid** : [Matrix4f](math.md#api-Matrix4f)
:   

*field* **bounds** : AABB
:   World-space bounds

*field* **maxDensity** : float
:   

*field* **texture** : cudaTextureObject_t
:   

**density**(pWorld) → float
:   Trilinearly interpolated value, 0 outside the grid; GPU only

## *struct* futaba::**MajorantGrid** <span class="src">medium/majorant_grid.cuh</span> { #api-MajorantGrid .api data-toc-label="MajorantGrid" }

The largest density in each block of 16³ voxels.

*field* **blockCount** : [Vector3i](math.md#api-Vector3)
:   

*field* **texture** : cudaTextureObject_t
:   

**blockMax**(x, y, z) → float
:   GPU only

## *struct* futaba::**MajorantSegment** <span class="src">medium/majorant_grid.cuh</span> { #api-MajorantSegment .api data-toc-label="MajorantSegment" }

The part [tMin, tMax] of a ray inside one block, with the block's majorant.

## *struct* futaba::**MajorantIterator** <span class="src">medium/majorant_grid.cuh</span> { #api-MajorantIterator .api data-toc-label="MajorantIterator" }

Walks a ray through the blocks of a [MajorantGrid](#api-MajorantGrid) with a 3D DDA.

**next**(segment) → bool
:   The next [MajorantSegment](#api-MajorantSegment); false once the ray leaves the grid

## *function* futaba::**createMajorantGrid** <span class="src">medium/majorant_grid.cuh</span> { #api-createMajorantGrid .api data-toc-label="createMajorantGrid" }

`createMajorantGrid(voxels, resolution)` builds and uploads the majorant grid of one density grid.

## *function* futaba::**createGridTexture** <span class="src">medium/grid_texture.cuh</span> { #api-createGridTexture .api data-toc-label="createGridTexture" }

`createGridTexture(values, resolution, filter)` copies a float grid into a 3D texture that reads 0 outside it; `releaseGridTexture` frees it.

## *struct* futaba::**BlackbodyEmission** <span class="src">medium/blackbody_emission.cuh</span> { #api-BlackbodyEmission .api data-toc-label="BlackbodyEmission" }

Light from a temperature grid; see [Heterogeneous medium](../media/heterogeneous.md).

*field* **enabled** : bool
:   

*field* **temperature** : [DensityGrid](#api-DensityGrid)
:   

*field* **scale, temperatureOffset, temperatureScale** : float
:   \(s\), \(T_0\) and \(k\)

*field* **table, tableOffset, tableSize, tableMaxKelvin** :
:   Blackbody colours from 0 K to tableMaxKelvin

**radiance**(p) → [Color3f](math.md#api-Vector3)
:   Emitted radiance at a world-space point

## *struct* futaba::**MediumInterface** <span class="src">medium/medium.cuh</span> { #api-MediumInterface .api data-toc-label="MediumInterface" }

Media on the two sides of a surface, stored per instance in MeshInstance::medium.

*field* **inside, outside** : int
:   Indices into Scene::media; -1 is vacuum

**isMediumTransition**() → bool
:   - **Returns** → bool: True if inside and outside differ

## *struct* futaba::**PhaseFunction** <span class="src">phase/phase.cuh</span> { #api-PhaseFunction .api data-toc-label="PhaseFunction" }

A phase function selected by `type` (Isotropic, HG); each call creates the model.

*field* **type** : [PhaseType](#api-PhaseType)
:   

*field* **g** : [Color3f](math.md#api-Vector3)
:   HG asymmetry in (-1, 1), per colour channel

**p**(wo, wi) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `wo, wi` ([Vector3f](math.md#api-Vector3)): Both pointing away from the scattering point
    - **Returns** → [Color3f](math.md#api-Vector3): Phase function value per colour channel

**sample**(wo, u) → [PhaseFunctionSample](#api-PhaseFunctionSample)
:   - **Parameter** `wo` ([Vector3f](math.md#api-Vector3))
    - **Parameter** `u` ([Point2f](math.md#api-Point3)): Uniform sample
    - **Returns** → [PhaseFunctionSample](#api-PhaseFunctionSample): Sampled direction wi with its value p and density pdf

**pdf**(wo, wi) → float
:   - **Parameter** `wo, wi` ([Vector3f](math.md#api-Vector3))
    - **Returns** → float: Solid-angle density of sample() choosing wi

## *enum* futaba::**PhaseType** <span class="src">phase/phase.cuh</span> { #api-PhaseType .api data-toc-label="PhaseType" }

Which model a [PhaseFunction](#api-PhaseFunction) creates.

- **Value** `PHASE_ID_ISOTROPIC`: [Isotropic](../phase/isotropic.md)
- **Value** `PHASE_ID_HG`: [Henyey–Greenstein](../phase/henyey-greenstein.md)

## *struct* futaba::**PhaseFunctionSample** <span class="src">phase/phase_sample.cuh</span> { #api-PhaseFunctionSample .api data-toc-label="PhaseFunctionSample" }

Result of phase function sampling.

*field* **p** : [Color3f](math.md#api-Vector3)
:   p(wo, wi) per colour channel

*field* **wi** : [Vector3f](math.md#api-Vector3)
:   Sampled direction

*field* **pdf** : float
:   Solid-angle density of wi

## *struct* futaba::**HGPhaseFunction** <span class="src">phase/hg.cuh</span> { #api-HGPhaseFunction .api data-toc-label="HGPhaseFunction" }

Henyey–Greenstein with one g per colour channel; samples one channel's lobe exactly (PBRT 4, 11.3.1) and returns the density averaged over the three lobes. See [Henyey–Greenstein](../phase/henyey-greenstein.md).

*field* **g** : [Color3f](math.md#api-Vector3)
:   Asymmetry in (-1, 1) per channel; g > 0 scatters forward

## *struct* futaba::**IsotropicPhaseFunction** <span class="src">phase/isotropic.cuh</span> { #api-IsotropicPhaseFunction .api data-toc-label="IsotropicPhaseFunction" }

Uniform over the sphere, 1 / 4π.
