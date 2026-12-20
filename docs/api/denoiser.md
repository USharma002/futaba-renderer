# Denoiser API

## *class* futaba::**Denoiser** <span class="src">denoiser/denoiser.h</span> { #api-Denoiser .api data-toc-label="Denoiser" }

OptiX AI denoiser, HDR model, with albedo and normal guides. Owns the denoiser state, scratch memory, the averaged guides and an output buffer.

**denoise**(film, tonemap, display)
:   Denoises the film's accumulated sum and writes the tone-mapped mean to display. Sets itself up on first use and on a size change; does nothing at 0 samples.

    - **Parameter** `film` (const [HDRFilm](camera.md#api-HDRFilm)&)
    - **Parameter** `tonemap` ([TonemapType](camera.md#api-TonemapType))
    - **Parameter** `display` (uchar4\*): Device RGBA8 buffer

**toBitmap**(film) → [Bitmap](camera.md#api-Bitmap)\*
:   Copies the last denoised image to the host as average radiance; the viewer saves it with Save EXR while the denoiser is on.

    - **Parameter** `film` (const [HDRFilm](camera.md#api-HDRFilm)&): The film that was denoised, for its sample count
    - **Returns** → [Bitmap](camera.md#api-Bitmap)\*: New bitmap, owned by the caller

## **futaba::toDisplayPixel**(linear, type) → uchar4 <span class="src">render/tonemap.cuh</span> { #api-toDisplayPixel .api data-toc-label="toDisplayPixel" }

Tone maps, converts to sRGB and quantises one pixel. Shared by the render and the denoiser.

- **Parameter** `linear` ([Color3f](math.md#api-Vector3)): Linear radiance
- **Parameter** `type` ([TonemapType](camera.md#api-TonemapType))
