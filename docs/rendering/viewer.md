# Interactive viewer

## Description

A NanoGUI window that renders one sample per frame and shows the running mean. CUDA writes straight into an OpenGL pixel buffer object, so the image never leaves the GPU.

Moving the camera or changing a setting clears the film. Tone mapping and the denoiser only change the display, so they do not.

| Panel | Settings |
|---|---|
| Side panel | Integrator, depths, NEE, antialiasing, vertex normals, camera |
| Render Settings | [Tone mapping](../features/tone-mapping.md), [light sampler](../lightsamplers/index.md), [denoiser](denoiser.md), accumulation |
| Material | Parameters of the clicked object's material |

The controls are on the [home page](../index.md#viewer).

## Material panel

Ctrl + click an object to edit its material while it renders. Ctrl + click the background to close the panel.

<figure>
<img alt="Material panel open beside a yellow preview ball" src="../images/material_panel.jpg"/>
<figcaption>The principled parameters of the ball, with the color picker open.</figcaption>
</figure>

- [Diffuse](../bsdfs/diffuse.md) and [Disney principled](../bsdfs/principled.md) materials can be edited.
- Click the color bar to open the picker. R, G and B are the linear values used in the scene file.
- Drag a bar to change its value, and click a section title to fold it.
- A material shared by several objects changes on all of them.
- A textured parameter keeps its texture, so its bar has no effect.
- Changes are not saved to the scene file, and loading a scene discards them.

## Files

- `src/gui/viewer.*`
- `src/gui/camera_controller.*`
- `src/gui/display.*`
- `src/gui/settings_panel.*`
- `src/gui/material_panel.*`
- `src/gui/axis_gizmo.*`

## API

[`Viewer`](../api/gui.md#api-Viewer), [`CameraController`](../api/gui.md#api-CameraController), [`Display`](../api/gui.md#api-Display), [`SettingsPanel`](../api/gui.md#api-SettingsPanel), [`MaterialPanel`](../api/gui.md#api-MaterialPanel), [`drawAxisGizmo`](../api/gui.md#api-drawAxisGizmo).

All entries: [Interactive viewer API](../api/gui.md).
