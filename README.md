# <img src="docs/images/futaba.svg" alt="" width="40" align="top"> Futaba Renderer

[![Documentation](https://img.shields.io/badge/📖_Documentation-Futaba_Renderer-blue?style=for-the-badge)](https://usharma002.github.io/futaba-renderer/index.html)
![C++17](https://img.shields.io/badge/C++17-%2300599C.svg?style=for-the-badge&logo=c%2B%2B&logoColor=white)
![CUDA](https://img.shields.io/badge/CUDA-%2376B900.svg?style=for-the-badge&logo=nvidia&logoColor=white)
![OptiX 9](https://img.shields.io/badge/OptiX-9.0-%2376B900.svg?style=for-the-badge&logo=nvidia&logoColor=white)
![Mitsuba 3 scenes](https://img.shields.io/badge/scenes-Mitsuba_3_XML-orange?style=for-the-badge)

Futaba is a learning-oriented, physically based renderer written in **C++ and CUDA** on **NVIDIA OptiX 9**. It reads [Mitsuba 3](https://www.mitsuba-renderer.org/) XML scenes, and each feature is compared against Mitsuba 3. The [documentation](https://usharma002.github.io/futaba-renderer/index.html) has a page per feature, the comparisons with Mitsuba 3 and the API reference.

![Chess](assets/chess.jpg)

## Renders

| Dragon Cornell Box | Depth of Field |
|:---:|:---:|
| ![Dragon Cornell Box](assets/dragon-cbox.png) | ![Depth of Field](assets/thinlens.png) |
| **Volumetric Cornell Box** | **Veach MIS** |
| ![Volumetric Cornell Box](assets/cbox-volume.jpg) | ![Veach MIS](assets/veach-mis.png) |
| **Ganesha in a Homogeneous Medium** | **Spaceship** |
| ![Ganesha](assets/ganesha.png) | ![Spaceship](assets/spaceship.png) |

## Visualizations

| Path Tracing | Albedo | Normals | Ambient Occlusion |
|:---:|:---:|:---:|:---:|
| ![Path Tracing](assets/modes/path.jpg) | ![Albedo](assets/modes/albedo.jpg) | ![Normals](assets/modes/normals.jpg) | ![Ambient Occlusion](assets/modes/ao.jpg) |
| **Depth** | **Heatmap** | **Phong** | **Primitives** |
| ![Depth](assets/modes/depth.jpg) | ![Heatmap](assets/modes/heatmap.jpg) | ![Phong](assets/modes/phong.jpg) | ![Primitives](assets/modes/primitives.jpg) |

## Project Goals

- **Educational**: understand physically based rendering from first principles, following PBRT and Mitsuba.
- **GPU performance**: OptiX hardware ray tracing, with the integrators running on the GPU.
- **Correctness**: check every feature against Mitsuba 3.
- **Modular architecture**: integrators, BSDFs, emitters, media, textures and sensors kept separate.

## Features

- **GPU rendering**: OptiX hardware ray tracing through one acceleration structure per mesh under an instance structure. A software BVH is kept for the heatmap mode.
- **Interactive viewer** (NanoGUI):

  ![Viewer](assets/futaba-window.png)

  - WASD to move, Q/E down and up, Shift to move faster, drag to look, scroll to zoom.
  - Ctrl + click an object to edit its material (diffuse and principled) while it renders:

    ![Material panel](docs/images/material_panel.jpg)

  - Orientation gizmo in the corner.
  - Side panel for the integrator, max depth, Russian roulette depth, next event estimation, anti-aliasing, smooth shading and field of view.
  - Render settings for tonemapping (Reinhard, ACES, Filmic), the light sampler (uniform, power, light BVH), the denoiser and accumulation.
  - Load scenes and save EXR images from the window.
- **Scene loading**:
  - Mitsuba 3 XML, with loading based on the Nori renderer.
  - Nested `<transform>` blocks, OBJ and PLY meshes, and the built-in `rectangle`, `cube`, `sphere`, `disk` and `cylinder`.
  - glTF models (`.gltf` and `.glb`) with their PBR materials.
  - Instancing with `shapegroup` and `instance`. Each mesh is stored once and placed by any number of instances.
- **Integrators**:
  - **Path tracing** with Russian roulette.
  - **Volumetric path tracing** in homogeneous media and NanoVDB grid media with blackbody emission, with isotropic and Henyey–Greenstein phase functions.
  - **Next event estimation** with multiple importance sampling, for area lights and the environment.
  - **Visualizations**: normals, albedo, ambient occlusion, depth, heatmap (traversal cost), Phong and primitives.
- **Materials**: diffuse, diffuse transmission, dielectric, rough dielectric, thin dielectric, mirror, conductor, rough conductor, plastic, rough plastic, Disney principled, microfacet and null, plus the `twosided` and `mask` wrappers. Rough materials use GGX or Beckmann.
- **Textures**: bitmap (PNG, JPG, EXR, HDR) and checkerboard textures, with sRGB to linear conversion. Textures can drive reflectance, transmittance, roughness and mask opacity. Normal maps and bump maps on any material.
- **Lights**: area lights on any mesh, with constant or textured radiance, point and spot lights, the constant sky, and environment maps importance-sampled over their pixels.
- **Camera**: perspective camera with thin-lens depth of field and anti-aliasing.
- **Film**: 32-bit HDR accumulation, shown through an OpenGL pixel buffer without a copy to the CPU, and saved as EXR.
- **Denoising**: the OptiX AI denoiser, guided by albedo and normal buffers.

### Denoising

| Noisy | Denoised |
|:---:|:---:|
| ![Noisy](assets/denoise-noisy.jpg) | ![Denoised](assets/denoise-denoised.jpg) |

### Offline rendering

```powershell
futaba scene.xml -o out.exr --spp 1024 --depth -1 --integrator path
```

`futaba` alone opens the viewer, and `futaba scene.xml` opens it with the scene loaded.

## Roadmap

- [x] Path tracing with Russian roulette
- [x] Next event estimation with MIS
- [x] Volumetric path tracing (homogeneous media, Henyey–Greenstein phase function)
- [x] Heterogeneous media (NanoVDB grids, blackbody emission)
- [x] Point and spot lights, textured area lights
- [x] Environment maps with importance sampling
- [x] Light BVH for scenes with many lights
- [x] Rough conductor, dielectric and plastic BSDFs (GGX and Beckmann)
- [x] Diffuse transmission and stochastic opacity masks
- [x] Disney principled BSDF
- [x] Image textures, normal and bump mapping
- [x] Thin-lens depth of field
- [x] Instancing
- [x] OptiX AI denoising with guide buffers
- [ ] Directional lights
- [ ] Lens distortion
- [ ] Chromatic aberration
- [ ] ReSTIR for direct lighting
- [ ] Path guiding (practical path guiding)
- [ ] Bidirectional path tracing
- [ ] Spectral rendering

## Architecture

### Rendering Pipeline

1. **Loader** (`src/parser`): parses the XML, loads meshes and images, and fills flat arrays on the CPU.
2. **Scene** (`src/scene`): the same arrays in GPU memory. Triangles, meshes, materials, emitters, textures and media refer to each other by index.
3. **Acceleration** (`src/accel`): one OptiX geometry structure per mesh, in object space, under an instance structure.
4. **Render** (`src/render`): one OptiX launch per frame. The ray generation program calls the selected integrator for each pixel and adds the sample to the film.
5. **Integrators, BSDFs, emitters** (`src/integrator`, `src/bsdfs`, `src/emitters`): device code, chosen by a type field and a `switch`.
6. **Film and display** (`src/films`, `src/gui`): HDR accumulation, optional denoising, tonemapping and display.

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
- NVIDIA OptiX SDK 9.0 (set `OPTIX_ROOT` if it is not in the default location)
- CMake 3.24+
- A C++17 compiler (MSVC 2019+, GCC or Clang)

### Build

```powershell
cmake -B build
```

```powershell
cmake --build build --config Release
```

## Documentation

The documentation is Markdown in `docs/`, one page per feature, built with [MkDocs Material](https://squidfunk.github.io/mkdocs-material/). The menu is the `nav` list in `mkdocs.yml`, so a new page is a new `.md` file plus one line there. Pushing to `main` publishes it through `.github/workflows/docs.yml`. To preview locally:

```powershell
pip install mkdocs-material
```

```powershell
mkdocs serve
```

## References and Credits

### Models and Scenes

- **Stanford 3D Scanning Repository**: [Stanford Computer Graphics Laboratory](https://graphics.stanford.edu/data/3Dscanrep/) (Stanford Dragon, Stanford Bunny).
- **Scenes**: [Benedikt Bitterli's Rendering Resources](https://benedikt-bitterli.me/resources/) (Cornell Box, Spaceship, Veach MIS and others).
- **Veach MIS**: Eric Veach (1997), [*Robust Monte Carlo Methods for Light Transport Simulation*](https://graphics.stanford.edu/papers/veach_thesis/).
- **The Cornell Box**: [Cornell University Program of Computer Graphics](https://www.graphics.cornell.edu/online/box/).

### Literature and Libraries

- Pharr, Jakob and Humphreys, *Physically Based Rendering: From Theory to Implementation*, 4th edition.
- [Mitsuba 3](https://www.mitsuba-renderer.org/), the scene format reference, and the Nori educational renderer.
- [NVIDIA OptiX](https://developer.nvidia.com/rtx/ray-tracing/optix).
- [TinyEXR](https://github.com/syoyo/tinyexr) for EXR input and output.
- [cgltf](https://github.com/jkuhlmann/cgltf) for reading glTF files.
- [NanoGUI](https://github.com/wjakob/nanogui) for the viewer.

## License

The code is released under the [MIT License](LICENSE). Third-party libraries in `ext/`, and the models and scenes shown in the renders, keep their own licenses.
