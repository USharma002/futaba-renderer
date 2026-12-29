# Futaba

Documentation of features, source files and API · [GitHub](https://github.com/USharma002/futaba-renderer)

<figure>
<img alt="Chess scene rendered by Futaba" src="images/chess_hero.jpg"/>
<figcaption>Glass chess set rendered by Futaba. <a href="gallery.html">View the gallery</a></figcaption>
</figure>

Futaba is a physically based renderer written in C++ and CUDA.

- **On the GPU.** Rays are traced with NVIDIA OptiX. Shading, sampling and integration run in CUDA code shared between host and device.
- **Nori and Mitsuba 3 scenes.** Both XML formats are read by one loader.
- **Interactive or offline.** Render in a NanoGUI viewer, or straight to EXR.
- **Checked against Mitsuba 3.** The comparisons are on each feature's page; hover or drag over an image to move the divider.

The menu on the left follows the code. Every feature has a page with a short description, the files that implement it and links to its API.

## Building and running

### Building {#build}

Requirements: CMake 3.24+, a C++17 compiler, the CUDA toolkit and the OptiX SDK 9.0. If OptiX is not in its default install folder, pass `-DOPTIX_ROOT=<path to the SDK>`.

```powershell
cmake -S . -B build
cmake --build build --config Release
```

The OptiX programs are compiled to PTX in the build directory and loaded at run time, so rebuild after changing GPU code.

### Command line {#cli}

```text
futaba                         open the viewer
futaba scene.xml               open the viewer with the scene loaded
futaba scene.xml -o out.exr    render without the viewer and save the image
```

| Option (with `-o`) | Meaning | Default |
|---|---|---|
| `--spp N` | Samples per pixel | Scene's `sample_count`, else 64 |
| `--depth N` | Maximum path depth, `-1` for unlimited | Scene's `max_depth`, else unlimited |
| `--width N`, `--height N` | Image size | Scene's film |
| `--integrator NAME` | `path`, `volpath`, `normals`, `ao`, `albedo`, `depth`, `phong`, `primitives`, `heatmap` | Scene's integrator, else `path` |
| `--light-sampler NAME` | `uniform`, `power`, `bvh` | `power` |

Offline renders use vertex normals and treat unlimited depth as 1024 bounces with Russian roulette.

### Interactive viewer {#viewer}

<figure>
<img alt="Futaba viewer" src="images/futaba_window.jpg"/>
<figcaption>The viewer with its settings panel.</figcaption>
</figure>

| Input | Action |
|---|---|
| W A S D | Move forward, left, back, right |
| Q / E | Move down / up |
| Shift | Move faster |
| Ctrl | Move slower |
| Mouse drag | Look around |
| Ctrl + click | Edit the object's material in the [material panel](rendering/viewer.md#material-panel) |
| Scroll | Zoom (field of view 5°–120°) |

The settings panel loads scenes, saves EXR, and sets the integrator, depths, NEE, antialiasing, vertex normals and camera. Its Render Settings dialog sets tone mapping, the [light sampler](lightsamplers/index.md), the [denoiser](rendering/denoiser.md) and accumulation.

## Architecture

### Frame pipeline {#pipeline}

| Stage | Where | What happens |
|---|---|---|
| Load | CPU | `loadScene()` parses the XML, loads meshes and images into a `LoadedScene`; `LoadedScene::upload()` copies it into the device-side `Scene` and builds the OptiX acceleration structures, one per mesh and one over the instances. |
| Launch | CPU | `renderFrame()` fills `FrameParams`. One `launchOptix()` call adds one sample to every pixel. |
| Ray generation | GPU | The selected [ray-generation program](rendering/pipeline.md) calls `renderPixel<mode>()` to seed the sampler and generate a camera ray. |
| Integration | GPU | `traceRay<mode>()` runs the path tracer, volumetric path tracer or selected diagnostic integrator. |
| Film | GPU | Each pixel accumulates linear radiance. In the viewer, Futaba tone maps the running mean into the OpenGL display buffer. |
| Save | CPU | `HDRFilm::toBitmap()` divides by the sample count; `Bitmap::saveEXR()` writes linear EXR. |

### Source tree {#tree}

| Directory | Purpose |
|---|---|
| `src/core`, `src/frame` | Vectors, points, matrices, rays, boxes, Fresnel, shading frame |
| `src/parser` | XML scenes, meshes, images and NanoVDB grids |
| `src/scene` | The scene in device memory and its upload |
| `src/shapes` | Triangles, meshes and instances |
| `src/accel` | OptiX acceleration structures; the software BVH for the heatmap |
| `src/materials`, `src/bsdfs` | Material parameters and BSDF models |
| `src/emitters` | Lights |
| `src/lightsamplers` | Choosing which light to sample |
| `src/medium`, `src/phase` | Participating media and phase functions |
| `src/textures` | Bitmap and checkerboard textures |
| `src/sampler` | Random numbers, warps, discrete distributions |
| `src/sensors`, `src/films` | Camera, accumulation buffer, EXR output |
| `src/integrator` | Light transport |
| `src/render` | Frame launch, OptiX programs, offline rendering |
| `src/denoiser` | OptiX AI denoiser |
| `src/gui` | NanoGUI viewer |

### Conventions {#conventions}

- **Host and device.** Functions marked `HD` compile for both CPU and GPU (`__host__ __device__ inline` under nvcc).
- **Directions.** \(\omega_o\) (`wo`) points from the surface towards the camera side of the path, \(\omega_i\) (`wi`) towards the light side; both point away from the surface.
- **Local frame.** BSDF models work in the shading frame, where the normal is \(+z\) and \(\cos\theta = w_z\).
- **Points and vectors** are distinct types: point − point = vector, point + vector = point.
- **Texture coordinates** follow Mitsuba: uv (0, 0) is the top-left corner of an image. OBJ files store v upwards, so the OBJ loader flips it; PLY and glTF files and built-in shapes are used as they are.
- **Colour** is linear RGB (`Color3f`, the same type as `Vector3f`).
- **Dispatch by type.** There are no virtual functions on the GPU; a `type` field and a `switch` select the model. `BSDF`, `PhaseFunction` and `Medium` create the model inside each call; `Emitter` stores it in a union.

<figure class="diagram">
<svg aria-label="Directions and the shading frame at a surface point" class="dg" role="img" viewbox="0 0 640 200">
<line class="ln" x1="120" x2="540" y1="160" y2="160"></line>
<text class="muted" x="470" y="182">surface</text>
<line class="ln" marker-end="url(#dg-arrow)" x1="330" x2="330" y1="160" y2="38"></line>
<text x="342" y="52"><tspan class="m">n</tspan> = +<tspan class="m">z</tspan></text>
<line class="acc" marker-end="url(#dg-arrow-acc)" x1="330" x2="205" y1="160" y2="68"></line>
<text x="140" y="58"><tspan class="m">ω</tspan><tspan class="m" dy="4" font-size="11">o</tspan><tspan dy="-4"> (wo): camera side</tspan></text>
<line class="acc" marker-end="url(#dg-arrow-acc)" x1="330" x2="458" y1="160" y2="64"></line>
<text x="452" y="54"><tspan class="m">ω</tspan><tspan class="m" dy="4" font-size="11">i</tspan><tspan dy="-4"> (wi): light side</tspan></text>
<path class="ln" d="M330,118 A42,42 0 0,1 363.6,134.8"></path>
<text class="m" x="344" y="112">θ</text>
<circle cx="330" cy="160" style="fill: var(--ink)" r="3.5"></circle>
<g transform="translate(60,128)">
<line class="ln" marker-end="url(#dg-arrow)" x1="0" x2="0" y1="0" y2="-50"></line>
<line class="ln" marker-end="url(#dg-arrow)" x1="0" x2="46" y1="0" y2="0"></line>
<line class="ln" marker-end="url(#dg-arrow)" x1="0" x2="-28" y1="0" y2="22"></line>
<text class="m" x="6" y="-48">z</text><text class="m" x="44" y="16">x</text><text class="m" x="-42" y="30">y</text>
</g>
<text class="muted" x="18" y="196">shading frame: cos θ = w<tspan dy="3" font-size="9">z</tspan></text>
</svg>
<figcaption>Both directions point away from the surface; BSDFs evaluate them in the shading frame, where the normal is +z.</figcaption>
</figure>
