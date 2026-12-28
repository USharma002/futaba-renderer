# Light samplers API

## *struct* futaba::**LightSampler** <span class="src">lightsamplers/light_sampler.cuh</span> { #api-LightSampler .api data-toc-label="LightSampler" }

Chooses the light for next event estimation with the sampler selected by `type`.

*field* **type** : [LightSamplerType](#api-LightSamplerType)
:   Set every frame from [RenderSettings](render.md#api-RenderSettings)

*field* **uniform** : [UniformLightSampler](#api-UniformLightSampler)
:   Selects from the emitter count alone.

*field* **power** : [PowerLightSampler](#api-PowerLightSampler)
:   Uses the cumulative power distribution built during scene upload.

*field* **bvh** : [BVHLightSampler](#api-BVHLightSampler)
:   Uses the light tree built during scene upload.

**choosesTriangle**() → bool
:   True if sample() also picks the triangle of an area light (BVH)

**sample**(ref, n, u) → [LightSample](#api-LightSample)
:   - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point; used by the BVH only
    - **Parameter** `n` ([Normal3f](math.md#api-Vector3)): Shading normal at ref, zero inside a medium; used by the BVH only
    - **Parameter** `u` (float): Uniform sample
    - **Returns** → [LightSample](#api-LightSample): Chosen light

**pmf**(ref, n, emitterId, triangleId) → float
:   - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point; used by the BVH only
    - **Parameter** `n` ([Normal3f](math.md#api-Vector3)): Shading normal at ref, zero inside a medium; used by the BVH only
    - **Parameter** `emitterId` (int): Index into Scene::emitters
    - **Parameter** `triangleId` (int): Triangle of an area light; used by the BVH only
    - **Returns** → float: Probability of sample() choosing that light

## *enum* futaba::**LightSamplerType** <span class="src">lightsamplers/light_sampler.cuh</span> { #api-LightSamplerType .api data-toc-label="LightSamplerType" }

- **Value** `Uniform`: [Uniform](../lightsamplers/uniform.md)
- **Value** `Power`: [Power](../lightsamplers/power.md), the default
- **Value** `BVH`: [BVH](../lightsamplers/bvh.md)

## *struct* futaba::**LightSample** <span class="src">lightsamplers/light_sample.cuh</span> { #api-LightSample .api data-toc-label="LightSample" }

*field* **emitterId** : int
:   Index into Scene::emitters, or −1

*field* **triangleId** : int
:   Index into the faces, or −1 to let the emitter choose

*field* **pmf** : float
:   Probability of choosing the light; 0 if there is none to choose

## *struct* futaba::**UniformLightSampler** <span class="src">lightsamplers/uniform.cuh</span> { #api-UniformLightSampler .api data-toc-label="UniformLightSampler" }

*field* **emitter_count** : uint32_t
:   Number of emitters in the scene

**sample**(u1) → [LightSample](#api-LightSample)
:   Every light equally often

**pmf**() → float
:   - **Returns** → float: 1 / emitter_count

## *struct* futaba::**PowerLightSampler** <span class="src">lightsamplers/power.cuh</span> { #api-PowerLightSampler .api data-toc-label="PowerLightSampler" }

*field* **emitterDist** : [DiscreteDistribution1D](sampling.md#api-DiscreteDistribution1D)
:   Over the lights, weighted by Emitter::power()

**sample**(u1) → [LightSample](#api-LightSample)
:   Returns an empty sample when total power is zero. Otherwise picks a light in proportion to its power.

**pmf**(emitterId) → float
:   - **Parameter** `emitterId` (int)
    - **Returns** → float: Probability of choosing that light

## *struct* futaba::**BVHLightSampler** <span class="src">lightsamplers/light_bvh.cuh</span> { #api-BVHLightSampler .api data-toc-label="BVHLightSampler" }

Walks down a tree over the lights; see [BVH light sampler](../lightsamplers/bvh.md).

*field* **nodes** : [LightBVHNode](#api-LightBVHNode)\*
:   Tree nodes; the first is the root

*field* **bitTrails** : uint32_t\*
:   Per light, bit i is 1 if its path goes right at depth i; only set for triangles

*field* **lightOffsets** : int\*
:   Per emitter, the value to add to a triangleId to get the light index

*field* **nodeCount** : uint32_t
:   0 if there are no lights in the tree

*field* **environmentId** : int
:   Emitter index of the environment light, or −1

**environmentPmf**() → float
:   Probability of choosing the environment light before the tree: 0 without one, 1 if the tree is empty, otherwise 1/2

**build**(lights, lightCount)
:   Builds the tree on the CPU. Needs lightOffsets to be set. Allocates nodes and bitTrails with new[]; the caller frees them.

    - **Parameter** `lights` ([LightBounds](#api-LightBounds)\*): One entry per light, reordered by the build; those without power stay out of the tree
    - **Parameter** `lightCount` (uint32_t)

**subDivide**(root, lights, left, right, bitTrail, depth)
:   Fills root with the lights from left up to, but not including, right, and builds the nodes below it

    - **Parameter** `root` ([LightBVHNode](#api-LightBVHNode)&): Node to fill
    - **Parameter** `lights` ([LightBounds](#api-LightBounds)\*): All lights
    - **Parameter** `left, right` (int): Range of lights
    - **Parameter** `bitTrail` (uint32_t): Path from the root of the tree to this node
    - **Parameter** `depth` (int): Depth of this node

**sortByAxis**(lights, left, right, axis)
:   Sorts a range of lights by their box centres along one axis

**splitCost**(node, axis, left, right) → float
:   - **Parameter** `node` ([LightBounds](#api-LightBounds)): Bounds of the node to split
    - **Parameter** `axis` (int): Split axis
    - **Parameter** `left, right` ([LightBounds](#api-LightBounds)): Bounds of the two sides
    - **Returns** → float: [Cost](../lightsamplers/bvh.md#building-the-tree) of the split

**M_omega**(cosTheta_o, cosTheta_e) → float
:   The [measure](../math/direction-cone.md#measure) of a cone of normals

*static* **importance**(bounds, ref, n) → float
:   - **Parameter** `bounds` ([LightBounds](#api-LightBounds)): Light or group
    - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point
    - **Parameter** `n` ([Normal3f](math.md#api-Vector3)): Shading normal at ref, zero inside a medium
    - **Returns** → float: Estimate of the light that reaches ref; 0 if none can

**sample**(ref, n, u) → [LightSample](#api-LightSample)
:   - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point
    - **Parameter** `n` ([Normal3f](math.md#api-Vector3)): Shading normal at ref, zero inside a medium
    - **Parameter** `u` (float): Uniform sample
    - **Returns** → [LightSample](#api-LightSample): Chosen light; empty if the walk reaches a node that cannot light ref

**pmf**(ref, n, emitterId, triangleId) → float
:   - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point
    - **Parameter** `n` ([Normal3f](math.md#api-Vector3)): Shading normal at ref, zero inside a medium
    - **Parameter** `emitterId` (int): Index into Scene::emitters
    - **Parameter** `triangleId` (int): Index into the faces
    - **Returns** → float: Probability of choosing that light. Not meaningful for lights without power, which are not in the tree.

## *struct* futaba::**LightBVHNode** <span class="src">lightsamplers/light_bvh.cuh</span> { #api-LightBVHNode .api data-toc-label="LightBVHNode" }

Node of the light tree. The left child of an inner node comes right after it.

*field* **bounds** : [LightBounds](#api-LightBounds)
:   Bounds of the lights below; the light itself in a leaf

*field* **rightChild** : int
:   Index of the right child, or −1 in a leaf

**isLeaf**() → bool
:   True if the node is a single light

## *struct* futaba::**LightBounds** <span class="src">lightsamplers/light_bvh.cuh</span> { #api-LightBounds .api data-toc-label="LightBounds" }

Where a light or group of lights is, which way it faces and how strong it is.

*field* **box** : [AABB](math.md#api-AABB)
:   World-space bounds

*field* **power** : float
:   Luminance times area, or luminance of the intensity for a point or spot light

*field* **normalCone** : [DirectionCone](math.md#api-DirectionCone)
:   Holds every normal

*field* **cosTheta_e** : float
:   Cosine of the largest angle from its normal at which a light emits

*field* **twoSided** : bool
:   True if any light emits from both sides

*field* **triangleId** : int
:   Index into the faces, or −1 if the light is not a triangle

*field* **emitterId** : int
:   Index into Scene::emitters, or −1 for a group

**centroid**() → [Point3f](math.md#api-Point3)
:   Centre of the box

*static* **Union**(a, b) → [LightBounds](#api-LightBounds)
:   Bounds of both groups together
