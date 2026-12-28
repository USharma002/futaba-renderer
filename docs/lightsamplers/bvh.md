# BVH light sampler

## Description

A tree over the lights, after [Conty Estevez and Kulla 2018](https://fpsunflower.github.io/ckulla/data/many-lights-hpg2018.pdf). Unlike [power sampling](power.md), the choice depends on the shading point: near lights that face it are picked more often than far ones or ones that face away.

Each leaf is one light: a triangle of an [area light](../emitters/area.md), a point light or a spot light. Each inner node bounds the lights below it. Sampling starts at the root and picks one child at a time, in proportion to an estimate of how much light it sends to the shading point.

## Light bounds

`LightBounds` holds what the estimate needs, for one light or a group:

| Field | Meaning | Group |
|---|---|---|
| `box` | [Box](../math/aabb.md) around the lights | Union |
| `power` | \(E\): luminance times area for a triangle, intensity for a point or spot light | Sum |
| `normalCone` | [Cone](../math/direction-cone.md) with axis \(w\) and half-angle \(\theta_o\) that holds every normal | Union |
| `cosTheta_e` | \(\cos\theta_e\), how far from its normal a light still emits | Smallest cosine |
| `twoSided` | Emits from both sides | True if any light is |

\(E\) is not the total flux: it is the light sent along the normal, which the estimate then scales by angle and distance.

| Light | \(\theta_o\) | \(\theta_e\) |
|---|---|---|
| Triangle | \(0\) | \(\pi / 2\) |
| Point | \(\pi\) | \(\pi / 2\) |
| Spot | Beam angle | Cutoff minus beam angle |

## Building the tree

The build starts with all lights and splits them in two until one is left. It sorts the lights by their box centres along each axis and tries every position between two neighbours. The split with the lowest cost wins:

$$
\text{cost} = K_r \left[ E_L \, M_A(L) \, M_\Omega(L) + E_R \, M_A(R) \, M_\Omega(R) \right]
$$

- \(M_A\) is the surface area of the box and \(M_\Omega\) the [measure of the cone](../math/direction-cone.md#measure). Lights end up together when they are close and face the same way.
- \(K_r\) is the longest side of the parent's box over its side along the split axis. It avoids thin boxes.

If no split has a usable cost, for example when all lights are points at the same place, one light is split off from the rest. Lights with no power stay out of the tree.

## Importance

The estimate for a node seen from a point \(x\) with shading normal \(n\) is

$$
I(x, n) = \frac{E \, |\cos\theta_i'|}{d^2} \cdot
\begin{cases}
\cos\theta' & \theta' < \theta_e \\
0 & \text{otherwise}
\end{cases}
$$

$$
\theta' = \max(\theta - \theta_o - \theta_u,\; 0)
\qquad
\theta_i' = \max(\theta_i - \theta_u,\; 0)
$$

- \(d\) is the distance to the centre of the box, at least half the radius of its bounding sphere.
- \(\theta\) is the angle between the cone axis \(w\) and the direction from the centre to \(x\). For two-sided lights the closer of \(w\) and \(-w\) counts.
- \(\theta_i\) is the angle between that direction and the line along \(n\), at most \(\pi / 2\).
- \(\theta_u\) is the half-angle of the bounding sphere seen from \(x\), and \(\pi\) inside it.

\(\theta'\) is therefore a lower bound on the angle between any normal in the node and the direction to \(x\), and \(\theta_i'\) does the same for the shading normal. A node gets zero only if none of its lights can reach \(x\). Inside the bounding sphere both cosines are 1.

The factor \(|\cos\theta_i'|\) lowers lights at grazing angles to the surface. It treats both sides of the surface alike, since light from behind matters for transmission. In a [medium](../media/index.md) there is no surface, so \(n\) is zero and the factor is 1.

## Sampling

At each inner node the left child is picked with probability \(I_L / (I_L + I_R)\). One random number is enough for the whole walk, since it is stretched back to \([0, 1)\) after each choice. The probability of the light is the product of the choices:

<figure class="diagram">
<svg class="dg" viewBox="0 0 560 262" role="img" text-anchor="middle" aria-label="A tree with four lights. With u = 0.7 the walk goes right with probability 3/4, u becomes 0.6, and it goes left with probability 2/3, reaching light C with probability 1/2.">
  <path class="ln" d="M264 44 L156 102 M134 134 L82 202 M146 134 L198 202 M426 134 L478 202"/>
  <path class="acc" d="M296 44 L404 102" marker-end="url(#dg-arrow-acc)"/>
  <path class="acc" d="M414 134 L364 200" marker-end="url(#dg-arrow-acc)"/>
  <circle cx="280" cy="36" r="17" class="light-mesh"/>
  <circle cx="140" cy="118" r="17" class="light-mesh"/>
  <circle cx="420" cy="118" r="17" class="light-mesh"/>
  <rect x="50" y="204" width="54" height="30" class="light-mesh"/>
  <rect x="176" y="204" width="54" height="30" class="light-mesh"/>
  <rect x="330" y="204" width="54" height="30" class="light-selected"/>
  <rect x="456" y="204" width="54" height="30" class="light-mesh"/>
  <text x="77" y="224">A</text>
  <text x="203" y="224">B</text>
  <text x="357" y="224">C</text>
  <text x="483" y="224">D</text>
  <text x="192" y="66">1/4</text>
  <text x="368" y="66">3/4</text>
  <text x="368" y="168">2/3</text>
  <text x="474" y="168">1/3</text>
  <text x="280" y="82" class="m">u = 0.7</text>
  <text x="492" y="122" class="m">u = 0.6</text>
  <text x="357" y="254" class="m">p(C) = 3/4 · 2/3 = 1/2</text>
</svg>
<figcaption>\(u = 0.7\) is above \(1/4\), so the walk goes right and \(u\) becomes \((0.7 - 0.25) / 0.75 = 0.6\). That is below \(2/3\), so it goes left to C.</figcaption>
</figure>

If neither child can light \(x\), the sampler returns no light. This happens when a group looks useful but none of its lights are. It adds noise but no bias, since those lights contribute nothing.

`pmf` walks down the same path for a given triangle and multiplies the same probabilities. Each triangle stores the path in a **bit trail**: bit \(i\) is 1 if the path goes right at depth \(i\). Point and spot lights need none, since a ray cannot hit them.

`pmf` has to get the same \(x\) and \(n\) as `sample`, or the MIS weights are wrong.

### Triangles

The tree picks a triangle, not just an emitter. `AreaEmitter` then samples a point on that triangle, and the factor \(1 / N_\text{tri}\) leaves its [density](../emitters/area.md#density).

### Environment light

An [environment map](../emitters/envmap.md) has no position, so it is not in the tree. It is picked first with probability \(1/2\), or 1 if the tree is empty.

## Limits

- Occlusion is ignored, as in the other samplers.
- Lights behind an opaque surface are still picked.
- A bit trail has 32 bits, so `pmf` is only right for triangles at most 32 levels deep. The build does not check this.
- Every light sample walks down the tree, and so does `pmf`. A frame takes longer than with the other samplers, which pays off when there are many lights.
- The paper's adaptive splitting, which samples several lights per point, is not implemented.

## Files

- `src/lightsamplers/light_bvh.cuh`
- `src/core/direction_cone.cuh`
- `src/scene/scene_upload.cpp` (`uploadLightBVH`)

## API

[`BVHLightSampler`](../api/lightsamplers.md#api-BVHLightSampler), [`LightBVHNode`](../api/lightsamplers.md#api-LightBVHNode), [`LightBounds`](../api/lightsamplers.md#api-LightBounds), [`DirectionCone`](../api/math.md#api-DirectionCone).

All entries: [Light samplers API](../api/lightsamplers.md).

## Renders

<figure>
<div class="compare">
<img alt="Power" src="../images/lightsampler_power_4spp.jpg"/>
<img alt="BVH" src="../images/lightsampler_bvh_4spp.jpg"/>
</div>
<figcaption>Zero Day, 283 area lights, 4 samples per pixel. Left: power, right: BVH.</figcaption>
</figure>
