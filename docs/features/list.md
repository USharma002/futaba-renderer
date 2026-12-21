# Feature list

| Feature | Description |
|---|---|
| [Core math](math.md) | Vectors, points, matrices, frames, Fresnel terms |
| [Scene loading](scene-loading.md) | Nori and Mitsuba 3 XML; OBJ, PLY and built-in shapes |
| [GPU scene and ray tracing](gpu-scene.md) | Scene in device memory, instancing, two-level OptiX ray tracing of triangle meshes |
| [Camera, film and tone mapping](camera.md) | Pinhole and thin-lens camera, HDR film, tone mapping, EXR output |
| [Sampling](sampling.md) | Per-pixel random streams, warps, discrete distributions |
| [Textures](textures.md) | Bitmap and checkerboard textures with wrapping and filtering; textured reflectance, transmittance, roughness and opacity; normal and bump maps |
| [BSDFs](../bsdfs/index.md) | Common BSDF interface, materials, microfacet distributions, twosided; one page per model: diffuse, diffuse transmission, mirror, smooth and rough conductors, plastics and dielectrics, thin dielectric, Nori microfacet, null, mask |
| [Emitters](../emitters/index.md) | Common light interface, MIS with BSDF sampling |
| Emitters: [Area lights](../emitters/area.md) | Constant or textured radiance on any shape |
| Emitters: [Point lights](../emitters/point.md) | Isotropic delta lights |
| Emitters: [Spot lights](../emitters/spot.md) | Delta lights in a cone with Mitsuba's falloff |
| Emitters: [Environment maps](../emitters/envmap.md) | Importance-sampled environment maps, constant sky |
| [Light samplers](../lightsamplers/index.md) | Light selection for next event estimation: uniform or by power |
| [Participating media](../media/index.md) | Homogeneous media, heterogeneous media from NanoVDB grids with blackbody emission, medium interfaces |
| [Phase functions](../phase/index.md) | Isotropic and per-channel Henyey–Greenstein, sampled exactly |
| Integrators: [Path tracer](../integrators/path.md) | Next event estimation, multiple importance sampling, Russian roulette |
| Integrators: [Volumetric path tracer](../integrators/volpath.md) | Homogeneous and grid media with delta and ratio tracking, NEE and MIS at scattering points |
| Integrators: [Debug integrators](../integrators/debug.md) | Normals, albedo, depth, AO, Phong, primitives, traversal heatmap |
| [Rendering pipeline](../rendering/pipeline.md) | Progressive accumulation and offline rendering from the command line |
| [Denoiser](../rendering/denoiser.md) | OptiX AI denoiser on the accumulated image |
| [Interactive viewer](../rendering/viewer.md) | NanoGUI window with camera controls and settings |
