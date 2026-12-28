# GPU scene and ray tracing API

## *struct* futaba::**Scene** <span class="src">scene/scene.cuh</span> { #api-Scene .api data-toc-label="Scene" }

The scene in device memory. Passed to kernels by value; the `set*` functions and `clear` run on the host.

*field* **vertexPositions, vertexNormals, vertexTexcoords, faces** : pointers
:   Device arrays shared by all meshes, in object space; faces hold vertex indices local to their mesh

*field* **meshes, instances, materials, emitters, textures** : pointers
:   Device arrays

*field* **hasPassThrough** : bool
:   Some material is null or masked, so shadow rays must step through hits instead of a single any-hit query

*field* **blasNodes, blasIndices** : pointers
:   Bottom-level BVHs of all meshes, concatenated; a mesh's root is at Mesh::bvhStart

*field* **tlas** : [BVH](#api-BVH)
:   Top-level BVH over the instances' world boxes, used by the heatmap integrator

*field* **lightSampler** : [LightSampler](lightsamplers.md#api-LightSampler)
:   Chooses the light for next event estimation

*field* **envmapDist** : [DiscreteDistribution2D](sampling.md#api-DiscreteDistribution2D)
:   Distribution over the envmap's pixels, weighted by luminance × sin θ; empty without an envmap

*field* **environmentId** : int
:   Index of the environment light, or −1

*field* **media** : [Medium](media.md#api-Medium)\*
:   Device array of media, with mediumCount

*field* **blackbody** : [Color3f](math.md#api-Vector3)\*
:   Device array of the colour tables of emissive grid media; see [BlackbodyEmission](media.md#api-BlackbodyEmission)

*field* **optix** : [OptixAccel](#api-OptixAccel)
:   Acceleration structure used for rendering

*field* **use_vertex_normals** : bool
:   Shade with interpolated vertex normals

*\_\_device\_\_* **intersect**(ray, t_min, t_max, rec) → bool
:   - **Parameter** `ray` ([Ray3f](math.md#api-Ray3f))
    - **Parameter** `t_min, t_max` (float): Segment
    - **Parameter** `rec` ([SurfaceInteraction](#api-SurfaceInteraction)&): Hit record (output)
    - **Returns** → bool: True if anything is hit; rec describes the closest hit

*\_\_device\_\_* **occluded**(ray, tmax) → bool
:   - **Parameter** `ray` ([Ray3f](math.md#api-Ray3f)): Shadow ray
    - **Parameter** `tmax` (float): Distance to the light
    - **Returns** → bool: True if anything blocks the ray in [ray.mint, tmax]

*\_\_device\_\_* **intersectBVH**(ray, si, stats) → bool
:   Closest hit through the software two-level BVH: walks the TLAS and, for each instance reached, its mesh's BLAS with the ray in object space.

    - **Parameter** `ray` ([Ray3f](math.md#api-Ray3f))
    - **Parameter** `si` ([SurfaceInteraction](#api-SurfaceInteraction)&): Hit record in world space (output)
    - **Parameter** `stats` ([TraversalStats](#api-TraversalStats)\*): Optional node and triangle counters
    - **Returns** → bool: True if anything is hit

**setTLAS**(bvh, indexCount)
:   Upload the top-level BVH built on the host.

**material**(si) → [Material](bsdf.md#api-Material)
:   - **Parameter** `si` ([SurfaceInteraction](#api-SurfaceInteraction))
    - **Returns** → [Material](bsdf.md#api-Material): Material of the hit instance

**texture**(id, uv) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `id` (int): Texture index
    - **Parameter** `uv` ([Point2f](math.md#api-Point3))
    - **Returns** → [Color3f](math.md#api-Vector3): Texture value

**albedo**(si) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `si` ([SurfaceInteraction](#api-SurfaceInteraction))
    - **Returns** → [Color3f](math.md#api-Vector3): Diffuse reflectance or tint at the hit, textured

**specular**(si) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `si` ([SurfaceInteraction](#api-SurfaceInteraction))
    - **Returns** → [Color3f](math.md#api-Vector3): Specular reflectance at the hit, textured

**bsdf**(si) → [BSDF](bsdf.md#api-BSDF)
:   - **Parameter** `si` ([SurfaceInteraction](#api-SurfaceInteraction))
    - **Returns** → [BSDF](bsdf.md#api-BSDF): BSDF at the hit, in its shading frame, with textures looked up

**emitterIdAt**(si) → int
:   - **Parameter** `si` ([SurfaceInteraction](#api-SurfaceInteraction))
    - **Returns** → int: Light attached to the hit instance, or −1

**evalLight**(id, si) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `id` (int): Emitter index
    - **Parameter** `si` ([SurfaceInteraction](#api-SurfaceInteraction)): Point on the light; si.wo points away from it
    - **Returns** → [Color3f](math.md#api-Vector3): Emitted radiance

**pdfLight**(id, ref, n, si) → float
:   - **Parameter** `id` (int)
    - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point
    - **Parameter** `n` ([Normal3f](math.md#api-Vector3)): Shading normal at ref, zero inside a medium
    - **Parameter** `si` ([SurfaceInteraction](#api-SurfaceInteraction)): Point on the light
    - **Returns** → float: Solid-angle density of sampleLight() choosing that point, including the light choice

**sampleLight**(ref, n, u1, u2) → [EmitterSample](emitters.md#api-EmitterSample)
:   - **Parameter** `ref` ([Point3f](math.md#api-Point3)): Shading point
    - **Parameter** `n` ([Normal3f](math.md#api-Vector3)): Shading normal at ref, zero inside a medium
    - **Parameter** `u1` (float): Selects an emitter through [LightSampler](lightsamplers.md#api-LightSampler)
    - **Parameter** `u2` ([Point2f](math.md#api-Point3)): Samples the selected emitter
    - **Returns** → [EmitterSample](emitters.md#api-EmitterSample): The PDF includes the probability of selecting the emitter. A failed selection returns an empty sample.

**setGeometry, setMeshes, setInstances, setBLASNodes, setBLASIndices, setMaterials, setEmitters, setMedia**(data, count)
:   Upload an array to the device. setMedia also takes the grids' voxels and copies each grid into a texture, and the blackbody tables.

    - **Parameter** `data` (const T\*): Host array
    - **Parameter** `count` (uint32_t)

**setTextures**(data, count, texels)
:   Upload the textures and create a CUDA texture object for each bitmap. Textures of the same image share its pixels.

    - **Parameter** `data` (const [Texture](textures.md#api-Texture)\*)
    - **Parameter** `count` (uint32_t)
    - **Parameter** `texels` (const uint32_t\*): Pixels of all images (LoadedScene::texels)

**setEmitterDistribution**(dist)
:   - **Parameter** `dist` ([DiscreteDistribution1D](sampling.md#api-DiscreteDistribution1D)): Power sampler distribution over emitters

**setLightBVH**(host, lightCount)
:   Upload the light tree.

    - **Parameter** `host` ([BVHLightSampler](lightsamplers.md#api-BVHLightSampler)): Tree built on the CPU
    - **Parameter** `lightCount` (uint32_t): Length of its bit trails

**setEnvmapDistribution**(dist)
:   Upload the envmap's CDF arrays.

    - **Parameter** `dist` ([DiscreteDistribution2D](sampling.md#api-DiscreteDistribution2D)): Host distribution

**clear**()
:   Free all device memory.

## *struct* futaba::**SurfaceInteraction** <span class="src">integrator/surface_interaction.cuh</span> { #api-SurfaceInteraction .api data-toc-label="SurfaceInteraction" }

A ray hit.

*field* **t** : float
:   Ray distance; infinity if there is no hit

*field* **p** : [Point3f](math.md#api-Point3)
:   Position

*field* **n** : [Normal3f](math.md#api-Vector3)
:   Geometric normal

*field* **wo** : [Vector3f](math.md#api-Vector3)
:   Direction back along the incoming ray

*field* **uv** : [Point2f](math.md#api-Point3)
:   Texture coordinates

*field* **shape_id, prim_id, material_id** : int
:   Identifiers of the hit

*field* **frame** : [Frame](math.md#api-Frame)
:   Shading frame; frame.n is the shading normal

*field* **dpdu, dpdv** : [Vector3f](math.md#api-Vector3)
:   Surface derivatives along texture u and v; zero without UVs

**is_valid**() → bool
:   - **Returns** → bool: True if t is finite

**to_world, to_local**(v) → [Vector3f](math.md#api-Vector3)
:   - **Parameter** `v` ([Vector3f](math.md#api-Vector3))
    - **Returns** → [Vector3f](math.md#api-Vector3): v converted with the shading frame

**spawn_ray**(d) → [Ray3f](math.md#api-Ray3f)
:   - **Parameter** `d` ([Vector3f](math.md#api-Vector3)): Direction
    - **Returns** → [Ray3f](math.md#api-Ray3f): Ray from p, offset along n towards d by 8.9·10<sup>−5</sup>(1 + max\|p<sub>i</sub>\|), with mint = 0

## *struct* futaba::**TraversalStats** <span class="src">integrator/surface_interaction.cuh</span> { #api-TraversalStats .api data-toc-label="TraversalStats" }

Traversal cost of one ray, counted by the software BVH for the heatmap integrator.

*field* **nodeVisits** : int
:   BVH nodes visited

*field* **triTests** : int
:   Ray–triangle tests

## *struct* futaba::**Triangle** <span class="src">shapes/triangle.cuh</span> { #api-Triangle .api data-toc-label="Triangle" }

One triangle of a mesh, in the mesh's object space, with its per-vertex data. Material, light and placement come from the [MeshInstance](#api-MeshInstance) that is hit.

*field* **p0, p1, p2** : [Point3f](math.md#api-Point3)
:   Vertices

*field* **n0, n1, n2** : [Vector3f](math.md#api-Vector3)
:   Vertex normals, valid if has_normals

*field* **uv0, uv1, uv2** : [Point2f](math.md#api-Point3)
:   Texture coordinates, valid if has_uvs

**intersect**(r, t_min, t_max, rec, use_vertex_normals) → bool
:   - **Parameter** `r` ([Ray3f](math.md#api-Ray3f))
    - **Parameter** `t_min, t_max` (float)
    - **Parameter** `rec` ([SurfaceInteraction](#api-SurfaceInteraction)&): Output
    - **Parameter** `use_vertex_normals` (bool)
    - **Returns** → bool: Möller–Trumbore test; fills rec on a hit

**fillHit**(r, t, u, v, rec, use_vertex_normals)
:   Fill a hit record: position, normals, UV and shading frame.

    - **Parameter** `r` ([Ray3f](math.md#api-Ray3f))
    - **Parameter** `t` (float): Hit distance
    - **Parameter** `u, v` (float): Barycentrics of p1 and p2
    - **Parameter** `rec` ([SurfaceInteraction](#api-SurfaceInteraction)&): Output
    - **Parameter** `use_vertex_normals` (bool)

**area**() → float
:   Area in object space

**area**(toWorld) → float
:   Area after toWorld

**normal**() → [Normal3f](math.md#api-Vector3)
:   - **Returns** → [Normal3f](math.md#api-Vector3): Geometric normal, following the winding p0 → p1 → p2

**centroid**() → [Point3f](math.md#api-Point3)
:   

**uvDerivatives**(dpdu, dpdv)
:   - **Parameter** `dpdu, dpdv` ([Vector3f](math.md#api-Vector3)&): Derivatives of the position along texture u and v (output); zero for degenerate UVs

**sampleSurface**(s) → [Point3f](math.md#api-Point3)
:   - **Parameter** `s` ([Point2f](math.md#api-Point3)): Uniform sample
    - **Returns** → [Point3f](math.md#api-Point3): Point uniformly distributed by area

**sampleSurface**(s, uv) → [Point3f](math.md#api-Point3)
:   - **Parameter** `s` ([Point2f](math.md#api-Point3)): Uniform sample
    - **Parameter** `uv` ([Point2f](math.md#api-Point3)&): Texture coordinates of the point, as fillHit computes them (output)
    - **Returns** → [Point3f](math.md#api-Point3): The same point as sampleSurface(s)

**pdfSurface**() → float
:   - **Returns** → float: 1 / area

## *struct* futaba::**Mesh** <span class="src">shapes/mesh.cuh</span> { #api-Mesh .api data-toc-label="Mesh" }

One triangle mesh in object space: a range of vertices and a range of faces in the shared arrays (`MeshBuffers`), used by every instance of it.

*field* **vertexOffset, vertexCount** : uint32_t
:   Range of vertices

*field* **faceOffset, faceCount** : uint32_t
:   Range of faces

*field* **hasVertexNormals, hasVertexTexcoords** : bool
:   Whether the mesh has per-vertex normals and texture coordinates

*field* **bvhStart** : uint32_t
:   Root of the mesh's bottom-level BVH in Scene::blasNodes

**triangle**(buffers, face) → [Triangle](#api-Triangle)
:   The triangle of a face, with its vertex positions, normals and texture coordinates

**area**(buffers) → float
:   Surface area in object space, the same for every instance

**bounds**(buffers) → AABB
:   Bounds in object space

## *struct* futaba::**MeshInstance** <span class="src">shapes/instance.cuh</span> { #api-MeshInstance .api data-toc-label="MeshInstance" }

One placement of a mesh in the scene. Every shape is an instance, including shapes outside a shapegroup.

*field* **meshId** : uint32_t
:   Index into Scene::meshes

*field* **materialId** : int
:   Index into Scene::materials

*field* **emitterId** : int
:   Attached area light, or −1

*field* **medium** : [MediumInterface](media.md#api-MediumInterface)
:   Media inside and outside the shape

*field* **toWorld, toObject** : [Matrix4f](math.md#api-Matrix4f)
:   Object to world and its inverse

**area**(buffers, mesh) → float
:   Surface area in world space, summing each triangle's area after toWorld

## *struct* futaba::**OptixAccel** <span class="src">accel/optix_accel.cuh</span> { #api-OptixAccel .api data-toc-label="OptixAccel" }

OptiX two-level acceleration structure: one compacted GAS per mesh in object space, and an IAS over the instances.

*field* **handle** : unsigned long long
:   Traversable handle of the IAS, passed to optixTrace

*field* **ias** : void\*
:   Device memory of the IAS

*field* **gas, gasCount** : void\*\*, uint32_t
:   Device memory of each mesh's GAS

**build**(tris, meshes, meshCount, instances, instanceCount)
:   Build on the GPU. The IAS entry of instance i has instanceId i and the top three rows of its toWorld.

    - **Parameter** `tris` (const [Triangle](#api-Triangle)\*): Host triangles
    - **Parameter** `meshes` (const [Mesh](#api-Mesh)\*)
    - **Parameter** `meshCount` (uint32_t)
    - **Parameter** `instances` (const [MeshInstance](#api-MeshInstance)\*)
    - **Parameter** `instanceCount` (uint32_t)

**release**()
:   Free the device memory.

## **futaba::optixContext**() → OptixDeviceContext <span class="src">accel/optix_context.h</span> { #api-optixContext .api data-toc-label="optixContext" }

- **Returns** → OptixDeviceContext: The process-wide OptiX context, created on first use

## *struct* futaba::**BVH** <span class="src">accel/bvh.cuh</span> { #api-BVH .api data-toc-label="BVH" }

Software bounding volume hierarchy built with a binned SAH over boxes. Used for each mesh's bottom level and for the top level over instances; only the heatmap integrator traverses it, rendering uses OptiX.

**build**(boxes, centroids, count)
:   - **Parameter** `boxes` (const [AABB](math.md#api-AABB)\*): One box per primitive
    - **Parameter** `centroids` (const [Point3f](math.md#api-Point3)\*): Split positions of the primitives
    - **Parameter** `count` (uint32_t)

**buildBVH**(tris, triCount)
:   build() over the triangles' boxes and centroids.

    - **Parameter** `tris` (const [Triangle](#api-Triangle)\*)
    - **Parameter** `triCount` (uint32_t)

**intersect**(ray, tmin, tmax, tris, rec, use_vertex_normals, stats) → bool
:   - **Parameter** `ray` ([Ray3f](math.md#api-Ray3f))
    - **Parameter** `tmin, tmax` (float)
    - **Parameter** `tris` (const [Triangle](#api-Triangle)\*)
    - **Parameter** `rec` ([SurfaceInteraction](#api-SurfaceInteraction)&)
    - **Parameter** `use_vertex_normals` (bool)
    - **Parameter** `stats` ([TraversalStats](#api-TraversalStats)\*): Optional counters
    - **Returns** → bool: Closest hit
