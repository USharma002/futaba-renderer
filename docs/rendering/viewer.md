# Interactive viewer

## Description

A NanoGUI window that renders one sample per frame and shows the running mean. CUDA writes straight into an OpenGL pixel buffer object, so the image never leaves the GPU. Moving the camera or changing a setting clears the film, except tone mapping and the denoiser, which only change the display. The side panel holds the integrator, depths, NEE, anti-aliasing, vertex normals and the camera; the Render Settings dialog holds tone mapping, the [light sampler](../lightsamplers/index.md), the denoiser and accumulation.

## Files

- `src/gui/viewer.*`
- `src/gui/camera_controller.*`
- `src/gui/display.*`
- `src/gui/settings_panel.*`
- `src/gui/axis_gizmo.*`

## API

[`Viewer`](../api/gui.md#api-Viewer), [`CameraController`](../api/gui.md#api-CameraController), [`Display`](../api/gui.md#api-Display), [`SettingsPanel`](../api/gui.md#api-SettingsPanel), [`drawAxisGizmo`](../api/gui.md#api-drawAxisGizmo). All entries: [Interactive viewer API](../api/gui.md).
