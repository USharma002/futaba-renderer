# Denoiser

## Description

The OptiX AI denoiser with the HDR model. Two images guide it, which the [film](../features/film.md) accumulates alongside the colour:

- the average albedo of the first hit,
- its average shading normal in camera space.

It runs on the accumulated image after each frame and only changes the display, so switching it off shows the raw image. While it is on, Save EXR writes the denoised image.

Turn it on in Render Settings → Denoiser.

## Files

- `src/denoiser/denoiser.h`
- `src/denoiser/denoiser.cu`
- `src/render/tonemap.cuh` (`toDisplayPixel`)

## API

[`Denoiser`](../api/denoiser.md#api-Denoiser), [`toDisplayPixel`](../api/denoiser.md#api-toDisplayPixel).

All entries: [Denoiser API](../api/denoiser.md).

## Renders

**8 samples per pixel.** Fine detail is smoothed at low sample counts (the rivets under the dome); it returns as samples accumulate.

<figure>
<div class="compare">
<img alt="8 spp" src="../images/denoise_noisy.jpg"/>
<img alt="8 spp denoised" src="../images/denoise_denoised.jpg"/>
<img alt="Mitsuba 3, 2048 spp" src="../images/denoise_ref.jpg"/>
</div>
<figcaption>Top left: 8 spp, top right: the same denoised, bottom: Mitsuba 3 at 2048 spp.</figcaption>
</figure>
