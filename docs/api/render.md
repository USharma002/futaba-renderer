# Rendering pipeline API

## **futaba::renderFrame**(scene, camera, settings, film, display) <span class="src">render/renderer.h</span> { #api-renderFrame .api data-toc-label="renderFrame" }

Adds one sample per pixel.

- **Parameter** `scene` ([Scene](gpu-scene.md#api-Scene))
- **Parameter** `camera` ([PerspectiveCamera](camera.md#api-PerspectiveCamera))
- **Parameter** `settings` ([RenderSettings](#api-RenderSettings))
- **Parameter** `film` ([HDRFilm](camera.md#api-HDRFilm)&): Accumulation buffer; cleared first unless settings.accumulate
- **Parameter** `display` (uchar4\*) holds the tone-mapped mean for the viewer. Offline rendering passes `nullptr`.

## *struct* futaba::**RenderSettings** <span class="src">render/renderer.h</span> { #api-RenderSettings .api data-toc-label="RenderSettings" }

Options of a frame.

*field* **integrator** : [IntegratorType](#api-IntegratorType)
:   Path, Phong, AO, Normals, Albedo, Depth, Primitives, Heatmap or VolPath

*field* **lightSampler** : [LightSamplerType](lightsamplers.md#api-LightSamplerType)
:   Default Power

*field* **maxDepth, rrDepth** : int
:   Default 5 and 5

*field* **antialiasing** : bool
:   Jitter samples inside the pixel

*field* **nee** : bool
:   

*field* **vertexNormals** : bool
:   

*field* **tonemap** : [TonemapType](camera.md#api-TonemapType)
:   

*field* **denoise** : bool
:   Run the OptiX denoiser on the display (viewer only)

*field* **accumulate** : bool
:   Keep adding to the film

## *enum* futaba::**IntegratorType** <span class="src">render/renderer.h</span> { #api-IntegratorType .api data-toc-label="IntegratorType" }

The integrator [renderFrame](#api-renderFrame) runs.

- **Value** `Path`: [Path tracer](../integrators/path.md)
- **Value** `VolPath`: [Volumetric path tracer](../integrators/volpath.md)
- Values `Phong`, `AO`, `Normals`, `Albedo`, `Depth`, `Primitives`, `Heatmap`: [Debug integrators](../integrators/debug.md)

## *struct* futaba::**FrameParams** <span class="src">render/frame_params.h</span> { #api-FrameParams .api data-toc-label="FrameParams" }

Everything one OptiX launch needs; copied to constant memory each frame.

*field* **scene, camera, settings**
:   

*field* **accumulation** : [Color3f](math.md#api-Vector3)\*
:   Film sums

*field* **display** : uchar4\*
:   

*field* **width, height** : int
:   

*field* **sampleIndex** : int
:   Samples including this one

*field* **seed** : unsigned
:   Frame counter

*field* **albedoAccumulation, normalAccumulation** : [Color3f](math.md#api-Vector3)\*
:   Denoiser guide sums

## **futaba::launchOptix**(params) → bool <span class="src">render/optix_renderer.h</span> { #api-launchOptix .api data-toc-label="launchOptix" }

- **Parameter** `params` ([FrameParams](#api-FrameParams))
- **Returns** → bool: False if the pipeline is unavailable

## *\_\_device\_\_* **futaba::renderPixel**(x, y, p) <span class="src">render/render_pixel.cuh</span> { #api-renderPixel .api data-toc-label="renderPixel" }

`renderPixel<mode>()` seeds a sampler from the frame and pixel, traces one sample and updates the film. It writes the running mean only when a display buffer is supplied.

- **Parameter** `x, y` (int): Pixel
- **Parameter** `p` ([FrameParams](#api-FrameParams))

## *\_\_device\_\_* **futaba::traceRay**(ray, p, sampler) → [Color3f](math.md#api-Vector3) <span class="src">render/render_pixel.cuh</span> { #api-traceRay .api data-toc-label="traceRay" }

- **Parameter** `ray` ([Ray3f](math.md#api-Ray3f))
- **Parameter** `p` ([FrameParams](#api-FrameParams))
- **Parameter** `sampler` ([Sampler](sampling.md#api-Sampler)&)
- **Returns** → [Color3f](math.md#api-Vector3): Radiance from the integrator chosen in p.settings

## **futaba::renderOffline**(options) → bool <span class="src">render/offline.h</span> { #api-renderOffline .api data-toc-label="renderOffline" }

- **Parameter** `options` ([OfflineOptions](#api-OfflineOptions))
- **Returns** → bool: Loads, renders and saves an EXR; false after printing the reason

## *struct* futaba::**OfflineOptions** <span class="src">render/offline.h</span> { #api-OfflineOptions .api data-toc-label="OfflineOptions" }

Options of a render without the viewer. 0 or empty means the scene's value.

*field* **scenePath, outputPath** : std::string
:   

*field* **spp** : int
:   

*field* **maxDepth** : int
:   −1 is unlimited

*field* **width, height** : int
:   

*field* **integrator** : std::string
:   

*field* **lightSampler** : std::string
:   `uniform`, `power` or `bvh`; empty is `power`
