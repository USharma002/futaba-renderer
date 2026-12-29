# Interactive viewer API

## *class* futaba::**Viewer** <span class="src">gui/viewer.h</span> { #api-Viewer .api data-toc-label="Viewer" }

Main window, derived from nanogui::Screen. Owns the scene, camera, film and UI and runs the loop: input, one sample, draw.

**Viewer**(width, height)
:   - **Parameter** `width, height` (int): Window size

**run**()
:   Run until the window is closed.

**loadScene**(path)
:   Replace the scene and reset the camera from the file.

    - **Parameter** `path` (std::string): Scene file

## *class* futaba::**CameraController** <span class="src">gui/camera_controller.h</span> { #api-CameraController .api data-toc-label="CameraController" }

Fly camera: WASD to move, Q/E down and up, Shift faster, Ctrl slower, drag to look, scroll to zoom.

**lookAt**(origin, target, up, fov)
:   - **Parameter** `origin, target` ([Point3f](math.md#api-Point3))
    - **Parameter** `up` ([Vector3f](math.md#api-Vector3))
    - **Parameter** `fov` (float)

**setKey**(key, pressed)
:   - **Parameter** `key` (int): GLFW key
    - **Parameter** `pressed` (bool)

**update**(deltaSeconds) → bool
:   - **Parameter** `deltaSeconds` (float)
    - **Returns** → bool: True if the view changed

**rotate**(dxPixels, dyPixels) → bool
:   - **Parameter** `dxPixels, dyPixels` (float): Mouse movement

**zoom**(scrollAmount) → bool
:   - **Parameter** `scrollAmount` (float)

**setFov, setAperture, setFocusDistance**(value)
:   - **Parameter** `value` (float)

**camera**(aspect) → [PerspectiveCamera](camera.md#api-PerspectiveCamera)
:   - **Parameter** `aspect` (float)
    - **Returns** → [PerspectiveCamera](camera.md#api-PerspectiveCamera): Camera for the current view

## *class* futaba::**Display** <span class="src">gui/display.h</span> { #api-Display .api data-toc-label="Display" }

RGBA8 image that CUDA writes and OpenGL draws, shared through a pixel buffer object so it stays on the GPU.

**resize**(width, height)
:   - **Parameter** `width, height` (int)

**map**() → uchar4\*
:   - **Returns** → uchar4\*: Device pointer, valid until unmap()

**unmap**()
:   

**draw**(framebufferWidth, framebufferHeight)
:   Draw stretched to the framebuffer.

    - **Parameter** `framebufferWidth, framebufferHeight` (int)

## *class* futaba::**SettingsPanel** <span class="src">gui/settings_panel.h</span> { #api-SettingsPanel .api data-toc-label="SettingsPanel" }

The settings window. Edits RenderSettings in place and reports actions through callbacks.

*field* **Callbacks** : struct
:   loadScene, saveImage, restart, fovChanged, apertureChanged, focusDistanceChanged

**SettingsPanel**(screen, settings, callbacks)
:   - **Parameter** `screen` (nanogui::Screen\*)
    - **Parameter** `settings` ([RenderSettings](render.md#api-RenderSettings)&)
    - **Parameter** `callbacks` (Callbacks)

**setSceneInfo**(name, renderedTriangles, storedTriangles)
:   - **Parameter** `name` (std::string)
    - **Parameter** `renderedTriangles, storedTriangles` (size_t)

**setMaxDepth, setRrDepth**(depth)
:   Clamped to 4096.

**setFov, setFps**(value)
:   - **Parameter** `value` (float)

**setLens**(aperture, focusDistance)
:   - **Parameter** `aperture, focusDistance` (float)

**setLensRange**(maxAperture, minFocusDistance, maxFocusDistance)
:   Slider ranges, set from the scene's size when it loads.

    - **Parameter** `maxAperture, minFocusDistance, maxFocusDistance` (float)

## *class* futaba::**MaterialPanel** <span class="src">gui/material_panel.h</span> { #api-MaterialPanel .api data-toc-label="MaterialPanel" }

The [material window](../rendering/viewer.md#material-panel): the parameters of one material, grouped into sections.

**MaterialPanel**(screen)
:   - **Parameter** `screen` (nanogui::Screen\*)

**show**(material, onChange)
:   Open the window for a copy of the material.

    - **Parameter** `material` ([Material](bsdf.md#api-Material))
    - **Parameter** `onChange` (std::function): Receives the edited material each time a parameter moves

**hide**()
:   Close the window.

## **futaba::drawAxisGizmo**(vg, camera, windowWidth) <span class="src">gui/axis_gizmo.h</span> { #api-drawAxisGizmo .api data-toc-label="drawAxisGizmo" }

Draws the world axes as seen from the camera in the top-right corner.

- **Parameter** `vg` (NVGcontext\*)
- **Parameter** `camera` ([PerspectiveCamera](camera.md#api-PerspectiveCamera))
- **Parameter** `windowWidth` (int)
