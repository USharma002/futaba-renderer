# Integrators API

## *struct* futaba::**Path** <span class="src">integrator/path.cuh</span> { #api-Path .api data-toc-label="Path" }

Unidirectional path tracer with NEE and MIS (balance heuristic) and Russian roulette.

*field* **max_depth** : int
:   Maximum number of bounces

*field* **rr_depth** : int
:   Depth from which Russian roulette is used

*field* **nee** : bool
:   Use next event estimation

**Path**(max_d, rr_d, use_nee)
:   - **Parameter** `max_d` (int): Default 5
    - **Parameter** `rr_d` (int): Default 5
    - **Parameter** `use_nee` (bool): Default true

**sample**(ray, scene, sampler) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `ray` ([Ray3f](math.md#api-Ray3f)): Camera ray
    - **Parameter** `scene` ([Scene](gpu-scene.md#api-Scene))
    - **Parameter** `sampler` ([Sampler](sampling.md#api-Sampler)&)
    - **Returns** → [Color3f](math.md#api-Vector3): Radiance estimate along the ray

## **futaba::mis_weight**(a, b) → float <span class="src">integrator/path.cuh</span> { #api-mis_weight .api data-toc-label="mis_weight" }

- **Parameter** `a` (float): Density of the strategy used
- **Parameter** `b` (float): Density of the other strategy
- **Returns** → float: a / (a + b), or 0 if both are 0

## *struct* futaba::**VolPath** <span class="src">integrator/volpath.cuh</span> { #api-VolPath .api data-toc-label="VolPath" }

Volumetric path tracer with homogeneous and grid media, NEE and MIS at surfaces and scattering points. Same interface as Path; see [Volumetric path tracer](../integrators/volpath.md).
