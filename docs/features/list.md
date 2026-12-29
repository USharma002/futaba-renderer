# Feature list

## Foundations

| Feature | Description |
|---|---|
| [Core math](../math/index.md) | Vectors, points, matrices, Fresnel terms |
| Core math: [Frame](../math/frame.md) | Local coordinates at a surface point |
| Core math: [AABB](../math/aabb.md) | Bounding box with the ray slab test |
| Core math: [Direction cone](../math/direction-cone.md) | Bounds a set of directions, with the union of two cones |
| [Sampling](../sampling/index.md) | Random numbers and the distributions made from them |
| Sampling: [Random numbers](../sampling/random.md) | Independent stream per pixel and frame |
| Sampling: [Warps](../sampling/warps.md) | Disk, sphere, hemisphere, Beckmann and GGX |
| Sampling: [Discrete distributions](../sampling/distributions.md) | 1D and 2D sampling by weight |

## Scene

| Feature | Description |
|---|---|
| [Scene loading](scene-loading.md) | Nori and Mitsuba 3 XML; OBJ, PLY, glTF and built-in shapes |
| [GPU scene and ray tracing](gpu-scene.md) | Scene in device memory, instancing, two-level OptiX ray tracing of triangle meshes |
| [BVH](bvh.md) | Software two-level BVH with a binned SAH build, for the heatmap |

## Camera

| Feature | Description |
|---|---|
| [Camera](camera.md) | Pinhole and thin-lens perspective camera |

## Materials

| Feature | Description |
|---|---|
| [BSDFs](../bsdfs/index.md) | Common BSDF interface, materials, microfacet distributions, twosided; one page per model: diffuse, diffuse transmission, mirror, smooth and rough conductors, plastics and dielectrics, thin dielectric, Disney principled, Nori microfacet, null, mask |
| [Textures](textures.md) | Bitmap and checkerboard textures with wrapping and filtering; textured reflectance, transmittance, roughness and opacity |
| [Normal map](normalmap.md) | Shading normal from a texture |
| [Bump map](bumpmap.md) | Shading normal from a height texture |

## Lights

| Feature | Description |
|---|---|
| [Emitters](../emitters/index.md) | Common light interface, MIS with BSDF sampling |
| Emitters: [Area lights](../emitters/area.md) | Constant or textured radiance on any shape |
| Emitters: [Point lights](../emitters/point.md) | Isotropic delta lights |
| Emitters: [Spot lights](../emitters/spot.md) | Delta lights in a cone with Mitsuba's falloff |
| Emitters: [Environment maps](../emitters/envmap.md) | Importance-sampled environment maps, constant sky |
| [Light samplers](../lightsamplers/index.md) | Light selection for next event estimation: uniform, by power or with a light BVH |

## Volumes

| Feature | Description |
|---|---|
| [Participating media](../media/index.md) | Homogeneous media, heterogeneous media from NanoVDB grids with blackbody emission, medium interfaces |
| [Phase functions](../phase/index.md) | Isotropic and per-channel Henyey–Greenstein, sampled exactly |

## Integrators

| Feature | Description |
|---|---|
| Integrators: [Path tracer](../integrators/path.md) | Next event estimation, multiple importance sampling, Russian roulette |
| Integrators: [Volumetric path tracer](../integrators/volpath.md) | Homogeneous and grid media with delta and ratio tracking, NEE and MIS at scattering points |
| Integrators: [Debug integrators](../integrators/debug.md) | Normals, albedo, depth, AO, Phong, primitives, traversal heatmap |

## Image output

| Feature | Description |
|---|---|
| [Film](film.md) | HDR accumulation on the GPU, EXR output |
| [Tone mapping](tone-mapping.md) | Reinhard, ACES and filmic curves for display |
| [Denoiser](../rendering/denoiser.md) | OptiX AI denoiser on the accumulated image |

## Application

| Feature | Description |
|---|---|
| [Rendering pipeline](../rendering/pipeline.md) | Progressive accumulation and offline rendering from the command line |
| [Interactive viewer](../rendering/viewer.md) | NanoGUI window with camera controls and settings |
