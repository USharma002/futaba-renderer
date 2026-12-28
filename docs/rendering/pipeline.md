# Rendering pipeline

## Description

Each call to `renderFrame()` adds one sample per pixel:

1. It packs the scene, camera and settings into `FrameParams`.
2. `rendererFor()` selects an OptiX pipeline, cached after first use.
3. The ray-generation program calls `renderPixel<mode>()`, which generates a camera ray, traces it and accumulates linear radiance.

| Integrator | Ray-generation program |
|---|---|
| `path` | `__raygen__path` |
| `volpath` | `__raygen__volpath` |
| Phong, AO, normals, albedo, depth, primitives and heatmap | `__raygen__diagnostic` |

Each path tracer has its own compiled specialization. The diagnostic program selects its integrator at runtime.

## Output

The viewer displays the tone-mapped mean. When [denoising](denoiser.md) is enabled, the denoised image replaces it after the launch.

Offline rendering skips the display buffer and saves the linear mean to EXR.

## Files

- `src/render/renderer.h`
- `src/render/renderer.cu`
- `src/render/frame_params.h`
- `src/render/optix_renderer.*`
- `src/render/optix_programs.cu`
- `src/render/render_pixel.cuh`
- `src/render/scene_trace.cuh`
- `src/render/offline.*`
- `main.cpp`

## API

[`renderFrame`](../api/render.md#api-renderFrame), [`RenderSettings`](../api/render.md#api-RenderSettings), [`FrameParams`](../api/render.md#api-FrameParams), [`launchOptix`](../api/render.md#api-launchOptix), [`renderPixel`](../api/render.md#api-renderPixel), [`traceRay`](../api/render.md#api-traceRay), [`renderOffline`](../api/render.md#api-renderOffline), [`OfflineOptions`](../api/render.md#api-OfflineOptions).

All entries: [Rendering pipeline API](../api/render.md).
