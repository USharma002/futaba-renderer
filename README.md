# Futaba Renderer

Futaba is a learning-oriented, physically based path tracer written in **C++ and CUDA** on **NVIDIA OptiX 9**. It reads **Mitsuba 3 XML** scenes and is validated pixel by pixel against Mitsuba 3.

The full documentation, with a page per feature, comparisons with Mitsuba 3 and the API reference, is at **[usharma002.github.io/futaba-renderer/report.html](https://usharma002.github.io/futaba-renderer/report.html)** (source in [docs/report.html](docs/report.html)).

![Spaceship](assets/spaceship.png)

## Project Goals

- **Educational**: understand physically based rendering from first principles, following *PBRT* and Mitsuba.
- **GPU performance**: OptiX hardware ray tracing with the integrators running on the GPU.
- **Correctness**: every feature is checked against Mitsuba 3; the comparisons are on each feature's page in the documentation.
- **Modular architecture**: integrators, BSDFs, emitters, media, textures and sensors kept separate, selected on the GPU by a type field and a `switch`, with no virtual functions.

## Features

### Materials

`diffuse`, `dielectric`, `roughdielectric`, `thindielectric`, `mirror`, `conductor`, `roughconductor`, `plastic`, `roughplastic`, `microfacet`, `null`, plus `twosided`. Rough materials use GGX or Beckmann; `roughplastic` is isotropic only, as in Mitsuba. Conductors take `eta`/`k` directly or by material name.

![Materials](assets/materials.png)

### Textures, normal and bump maps

Bitmap (PNG, JPG, EXR, HDR) and checkerboard textures, for albedo and specular reflectance, with UV scale and offset. Normal maps and bump maps on any material.

![Textures](assets/textures.png)
![Bump and normal maps](assets/bumpmap.png)

### Lights and sampling

- **Area lights** on any mesh, with constant or **textured radiance** (a bitmap as `radiance`).
- **Point lights** (`point`) and **spot lights** (`spot`, with `cutoff_angle` and `beam_width` and Mitsuba's falloff), handled as delta lights in next event estimation.
- **Environment maps** (`envmap`), importance-sampled with a 2D CDF over the image, and the **constant** sky (`constant`).
- **Next event estimation with multiple importance sampling** for area lights and the environment, including rays that escape.

![Lights](assets/lights.png)
![Point, spot and textured area lights](assets/new-lights.png)
![Environment map](assets/envmap.png)
![Veach MIS](assets/veach-mis.png)

### Camera

Perspective camera with **thin-lens depth of field** (`aperture_radius`, `focus_distance`) and anti-aliasing.

![Thin lens](assets/thinlens.png)

### Shapes

OBJ and PLY meshes, and `rectangle`, `cube`, `sphere`, `disk`, `cylinder` (tessellated), with nested `<transform>` blocks.

**Instancing** with `shapegroup` and `instance`: each mesh is stored once in object space and placed by any number of instances, each with its own transform. Identical mesh files referenced by several shapes are loaded once. Rays are traced through a two-level OptiX structure (one geometry structure per mesh under an instance structure); the software BVH used by the heatmap is two-level as well.

![Instancing](assets/instancing.png)

### Integrators

`path`, the unidirectional path tracer with next event estimation and MIS.

`volpath`, for homogeneous media bounded by `null` shapes, with isotropic or Henyey–Greenstein phase functions.

![Ganesha scans filled with a homogeneous medium behind glass, Henyey–Greenstein g = −0.9 (left) and g = 0.9 (right)](assets/ganesha.png)

### Visualizations

Debug modes: `normals`, `albedo`, `ao`, `depth`, `heatmap` (traversal cost), `phong`, `primitives`.

![Integrators](assets/integrators.png)

Ambient occlusion (`ao`):

![Ambient occlusion](assets/ao.jpg)

### Viewer

![Interactive UI](assets/futaba-window.png)

- NanoGUI window with the image shared with OpenGL through a pixel buffer (no copy to the CPU).
- Free camera: **WASD** to move, **Q/E** down and up, **Shift** faster, drag to look, scroll to zoom.
- Side panel: integrator, max depth, Russian roulette depth, next event estimation, anti-aliasing, vertex normals, field of view.
- Render Settings dialog: tonemapping (Reinhard, ACES, Filmic), the **OptiX AI denoiser**, and accumulation.
- Load scenes and save EXR images from the window.

### Offline rendering

```powershell
futaba scene.xml -o out.exr --spp 1024 --depth -1 --integrator path
```

`futaba` alone opens the viewer; `futaba scene.xml` opens it with the scene loaded.

### Planned

- Directional lights.
- Chromatic aberration and lens distortion.
- Heterogeneous media.
- Disney BSDF.
- Path guiding (practical path guiding).
- Albedo and normal guide layers for the denoiser.

## Architecture

1. **Loader** (`src/parser`): parses the Mitsuba XML, loads meshes and images, and fills flat arrays on the CPU.
2. **Scene** (`src/scene`): the same arrays in GPU memory: triangles, meshes, materials, emitters, textures, media. They refer to each other by index.
3. **Acceleration** (`src/accel`): one OptiX geometry acceleration structure per mesh, in object space, under an instance acceleration structure.
4. **Render** (`src/render`): an OptiX launch per frame; the ray generation program calls the selected integrator for each pixel and adds the sample to the film.
5. **Integrators, BSDFs, emitters** (`src/integrator`, `src/bsdfs`, `src/emitters`): device code, dispatched by type with a `switch`.
6. **Film and display** (`src/films`, `src/gui`): HDR accumulation, optional denoising, tonemapping, and display.

```mermaid
flowchart TD
classDef cpu fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000;
classDef gpu fill:#e8f5e9,stroke:#2e7d32,stroke-width:2px,color:#000;
classDef data fill:#fff3e0,stroke:#e65100,stroke-width:2px,color:#000;

main[main.cpp]:::cpu
VIEW[Viewer]:::cpu
OFF[Offline render]:::cpu
SL[SceneLoader]:::cpu
CPU[Scene arrays on CPU]:::data
SCENE[Scene on GPU]:::data
GAS[OptiX IAS over per-mesh GAS]:::data
RF[renderFrame]:::cpu
RG[Ray generation]:::gpu
INTG[Integrator]:::gpu
FILM[HDRFilm]:::data
DN[OptiX denoiser]:::gpu
DISP[Display]:::cpu

main --> VIEW
main --> OFF
VIEW --> SL
OFF --> SL
SL --> CPU
CPU -->|upload| SCENE
SCENE --> GAS
VIEW --> RF
OFF --> RF
RF -->|optixLaunch| RG
RG --> INTG
INTG -->|trace and shade| SCENE
RG -->|accumulate| FILM
FILM --> DN
FILM --> DISP
DN --> DISP
```

## Building

### Prerequisites

- CUDA Toolkit
- OptiX SDK 9.0 (set `OPTIX_ROOT` if it is not in the default location)
- CMake 3.24+
- A C++17 compiler (MSVC 2019+, GCC or Clang)

### Build

```powershell
cmake -B build
```

```powershell
cmake --build build --config Release
```

## References

- Pharr, Jakob and Humphreys, *Physically Based Rendering: From Theory to Implementation*, 4th edition.
- [Mitsuba 3](https://www.mitsuba-renderer.org/), and the Nori educational renderer.
- [NVIDIA OptiX](https://developer.nvidia.com/rtx/ray-tracing/optix).
- [TinyEXR](https://github.com/syoyo/tinyexr) for EXR input and output.

## License

This project is created for educational purposes.
