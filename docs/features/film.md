# Film

## Description

`HDRFilm` holds the image on the GPU while it renders. Each frame adds one sample per pixel to a running sum of linear radiance, and the image is the sum divided by the sample count:

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 190" role="img" aria-label="Each frame adds one sample per pixel to a sum; dividing by the sample count gives the mean, which is tone mapped for display or saved linear as EXR">
  <rect x="10" y="70" width="120" height="54" rx="4" style="fill: var(--side); stroke: var(--dim)"/>
  <text x="70.0" y="93.0" text-anchor="middle" style="font-size: 13px">one sample</text>
  <text x="70.0" y="112.0" text-anchor="middle" class="muted" style="font-size: 12px">per pixel</text>
  <rect x="180" y="70" width="110" height="54" rx="4" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent)"/>
  <g class="code"><text x="235" y="93.0" text-anchor="middle" style="font-size: 13px">d_pixels</text></g>
  <text x="235" y="112.0" text-anchor="middle" class="muted" style="font-size: 12px">sum</text>
  <rect x="410" y="70" width="75" height="54" rx="4" style="fill: var(--side); stroke: var(--dim)"/>
  <text x="447.5" y="102.0" text-anchor="middle" style="font-size: 13px">mean</text>
  <path d="M130,97 H174" class="ln" marker-end="url(#dg-arrow)"/>
  <text x="152" y="88" text-anchor="middle">+</text>
  <path d="M290,97 H404" class="ln" marker-end="url(#dg-arrow)"/>
  <g class="code"><text x="347" y="87" text-anchor="middle" style="font-size: 11px">÷ sampleCount</text></g>
  <path d="M485,88 L533,52" class="ln" marker-end="url(#dg-arrow)"/>
  <path d="M485,106 L533,142" class="ln" marker-end="url(#dg-arrow)"/>
  <rect x="540" y="22" width="90" height="54" rx="4" style="fill: var(--side); stroke: var(--dim)"/>
  <text x="585.0" y="45.0" text-anchor="middle" style="font-size: 13px">display</text>
  <text x="585.0" y="64.0" text-anchor="middle" class="muted" style="font-size: 12px">tone mapped</text>
  <rect x="540" y="118" width="90" height="54" rx="4" style="fill: var(--side); stroke: var(--dim)"/>
  <text x="585.0" y="141.0" text-anchor="middle" style="font-size: 13px">.exr</text>
  <text x="585.0" y="160.0" text-anchor="middle" class="muted" style="font-size: 12px">linear</text>
  <path d="M235,124 V160 H70 V130" class="ln" marker-end="url(#dg-arrow)"/>
  <text x="152" y="177" text-anchor="middle" class="muted" style="font-size: 12px">next frame</text>
</svg>
<figcaption>Samples are summed on the GPU. Dividing gives the current image at any time.</figcaption>
</figure>

Two more buffers sum the albedo and normal of the first hit, as guides for the [denoiser](../rendering/denoiser.md). `clear` sets everything to zero, for example when the camera moves.

`toBitmap` copies the mean to a `Bitmap` in host memory, which `saveEXR` writes as a linear HDR file. [Tone mapping](tone-mapping.md) is not applied to it.

## Files

- `src/films/hdrfilm.cuh`
- `src/films/bitmap.*`

## API

[`HDRFilm`](../api/camera.md#api-HDRFilm), [`Bitmap`](../api/camera.md#api-Bitmap).

All entries: [Camera, film and tone mapping API](../api/camera.md).
