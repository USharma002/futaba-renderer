# Interactive viewer

## Description

A NanoGUI window that renders one sample per frame and shows the running mean. CUDA writes straight into an OpenGL pixel buffer object, so the image never leaves the GPU.

Moving the camera or changing a setting clears the film. Tone mapping and the denoiser only change the display, so they do not.

| Panel | Settings |
|---|---|
| Side panel | Integrator, depths, NEE, antialiasing, vertex normals, camera |
| Render Settings | [Tone mapping](../features/tone-mapping.md), [light sampler](../lightsamplers/index.md), [denoiser](denoiser.md), accumulation |

The controls are on the [home page](../index.md#viewer).

## Files

- `src/gui/viewer.*`
- `src/gui/camera_controller.*`
- `src/gui/display.*`
- `src/gui/settings_panel.*`
- `src/gui/axis_gizmo.*`

## API

[`Viewer`](../api/gui.md#api-Viewer), [`CameraController`](../api/gui.md#api-CameraController), [`Display`](../api/gui.md#api-Display), [`SettingsPanel`](../api/gui.md#api-SettingsPanel), [`drawAxisGizmo`](../api/gui.md#api-drawAxisGizmo).

All entries: [Interactive viewer API](../api/gui.md).
