# Emitters API

## *struct* futaba::**Emitter** <span class="src">emitters/emitter.cuh</span> { #api-Emitter .api data-toc-label="Emitter" }

One light. Holds one model in a union, selected by `type` (None, Area, Envmap, Point, Spot; constant is an Envmap).

*field* **type** : [EmitterType](#api-EmitterType)
:   

*field* **area** : [AreaEmitter](#api-AreaEmitter)
:   

*field* **envmap** : [EnvmapEmitter](#api-EnvmapEmitter)
:   

*field* **point** : [PointLightEmitter](#api-PointLightEmitter)
:   

*field* **spot** : [SpotLightEmitter](#api-SpotLightEmitter)
:   

**eval**(si, ctx) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `si` ([SurfaceInteraction](gpu-scene.md#api-SurfaceInteraction)): Point on the light; si.wo points away from it
    - **Parameter** `ctx` ([EmitterContext](#api-EmitterContext))
    - **Returns** → [Color3f](math.md#api-Vector3): Emitted radiance

**pdf**(ref, lightHit, ctx, triangleChosen) → float
:   - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point
    - **Parameter** `lightHit` ([SurfaceInteraction](gpu-scene.md#api-SurfaceInteraction)): Point on the light
    - **Parameter** `ctx` ([EmitterContext](#api-EmitterContext))
    - **Parameter** `triangleChosen` (bool): The light sampler already picked the triangle; used by area lights only
    - **Returns** → float: Solid-angle density of sample() choosing lightHit

**sample**(ref, u, ctx, triangleId) → [EmitterSample](#api-EmitterSample)
:   - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point
    - **Parameter** `u` ([Point2f](math.md#api-Point3)): Uniform sample
    - **Parameter** `ctx` ([EmitterContext](#api-EmitterContext))
    - **Parameter** `triangleId` (int): Triangle the light sampler chose, or −1; used by area lights only
    - **Returns** → [EmitterSample](#api-EmitterSample): Sampled point and direction

**luminance**(ctx) → float
:   Luminance of the light's emission, from the member of type

**power**(ctx) → float
:   Emitted flux, used to choose lights for NEE

## *enum* futaba::**EmitterType** <span class="src">emitters/emitter.cuh</span> { #api-EmitterType .api data-toc-label="EmitterType" }

Which member of an [Emitter](#api-Emitter) is valid.

- **Value** `None`: Unset
- **Value** `Area`: [Area light](../emitters/area.md)
- **Value** `Envmap`: [Environment map](../emitters/envmap.md) or constant sky
- **Value** `Point`: [Point light](../emitters/point.md)
- **Value** `Spot`: [Spot light](../emitters/spot.md)

## *struct* futaba::**AreaEmitter** <span class="src">emitters/area.cuh</span> { #api-AreaEmitter .api data-toc-label="AreaEmitter" }

Light on a shape instance. Sampling picks one of the mesh's triangles uniformly unless the light sampler chose one, then a point uniformly on it, moves it to world space and converts the density to solid angle with the world-space triangle area.

*field* **radiance** : [Color3f](math.md#api-Vector3)
:   Constant radiance; the texture's mean when textured

*field* **twoSided** : bool
:   Emit from both sides

*field* **instanceId** : uint32_t
:   Index into Scene::instances

*field* **textureId** : int
:   Radiance texture, or −1; replaces radiance in eval and sample

**luminance**(ctx) → float
:   Luminance of radiance, which holds the texture's mean for textured lights

**power**(ctx) → float
:   π × world area × luminance, doubled if two-sided

**bounds**(triangleId, ctx) → [LightBounds](lightsamplers.md#api-LightBounds)
:   - **Parameter** `triangleId` (int): One of the mesh's triangles
    - **Parameter** `ctx` ([EmitterContext](#api-EmitterContext))
    - **Returns** → [LightBounds](lightsamplers.md#api-LightBounds): That triangle for the light BVH; the caller sets emitterId

## *struct* futaba::**PointLightEmitter** <span class="src">emitters/point.cuh</span> { #api-PointLightEmitter .api data-toc-label="PointLightEmitter" }

Isotropic point light. A delta light: eval and pdf return 0, sample returns intensity / d² with density 1 and isDelta set.

*field* **intensity** : [Color3f](math.md#api-Vector3)
:   Radiant intensity

*field* **position** : [Point3f](math.md#api-Point3)
:   World-space position

**luminance**(ctx) → float
:   Luminance of intensity

**power**(ctx) → float
:   4π × luminance

**bounds**(ctx) → [LightBounds](lightsamplers.md#api-LightBounds)
:   The light for the light BVH, shining in every direction

## *struct* futaba::**SpotLightEmitter** <span class="src">emitters/spotlight.cuh</span> { #api-SpotLightEmitter .api data-toc-label="SpotLightEmitter" }

Point light restricted to a cone, with Mitsuba 3's falloff, linear in angle between the beam width and the cutoff. A delta light like PointLightEmitter.

*field* **intensity** : [Color3f](math.md#api-Vector3)
:   Intensity on the axis

*field* **position, axis** : [Point3f](math.md#api-Point3), [Vector3f](math.md#api-Vector3)
:   Origin and +z of to_world

*field* **cosBeam, cosCutoff** : float
:   Cosines of the half-angles, for the early tests

*field* **cutoff, invTransition** : float
:   Cutoff angle in radians and 1 / (cutoff − beam)

**falloff**(cosTheta) → float
:   - **Parameter** `cosTheta` (float): Cosine between the axis and the direction to the shaded point
    - **Returns** → float: 1 inside the beam, 0 outside the cutoff, linear in angle between

**luminance**(ctx) → float
:   Luminance of intensity

**power**(ctx) → float
:   2π(1 − (cosBeam + cosCutoff) / 2) × luminance

**bounds**(ctx) → [LightBounds](lightsamplers.md#api-LightBounds)
:   The light for the light BVH, with the beam as its cone of normals

## *struct* futaba::**EnvmapEmitter** <span class="src">emitters/envmap.cuh</span> { #api-EnvmapEmitter .api data-toc-label="EnvmapEmitter" }

Latitude-longitude environment map at infinity, importance-sampled over its pixels by luminance × sin θ. Also used for the constant emitter (1×1 white texel).

*field* **scale** : [Color3f](math.md#api-Vector3)
:   

*field* **frame** : [Frame](math.md#api-Frame)
:   Local (y up) to world

*field* **textureId** : int
:   The image

*field* **sceneRadius** : float
:   Set on upload; sampled points lie at twice this distance

**luminance**(ctx) → float
:   Luminance of scale × the image's mean colour (a plain pixel average)

**power**(ctx) → float
:   4π² × sceneRadius² × luminance

## *struct* futaba::**EmitterSample** <span class="src">emitters/emitter_sample.cuh</span> { #api-EmitterSample .api data-toc-label="EmitterSample" }

Result of light sampling.

*field* **p** : [Point3f](math.md#api-Point3)
:   Point on the light

*field* **wi** : [Vector3f](math.md#api-Vector3)
:   Unit direction from the shading point to p

*field* **dist** : float
:   Distance to p

*field* **pdf** : float
:   Solid-angle density; 0 if sampling failed

*field* **value** : [Color3f](math.md#api-Vector3)
:   Radiance, or intensity / d² for a delta light

*field* **isDelta** : bool
:   Point or spot light: no MIS against BSDF sampling

**is_valid**() → bool
:   - **Returns** → bool: pdf > 0

## *struct* futaba::**EmitterContext** <span class="src">emitters/emitter_sample.cuh</span> { #api-EmitterContext .api data-toc-label="EmitterContext" }

Scene arrays a light needs on the device.

*field* **buffers** : MeshBuffers
:   Vertices and faces, in object space

*field* **meshes, instances** : const [Mesh](gpu-scene.md#api-Mesh)\*, const [MeshInstance](gpu-scene.md#api-MeshInstance)\*
:   To find an area light's triangles and transform

*field* **textures** : const [Texture](textures.md#api-Texture)\*
:   

*field* **envmapDist** : const [DiscreteDistribution2D](sampling.md#api-DiscreteDistribution2D)\*
:   Scene::envmapDist
