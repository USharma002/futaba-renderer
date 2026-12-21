# Camera, film and tone mapping

## Description

A perspective camera with an optional thin lens: with `apertureRadius > 0` rays start on the lens disk and converge on the focus plane. The field of view is stored vertically; the loader converts Nori and Mitsuba `fov_axis` settings. `HDRFilm` accumulates linear radiance per pixel on the GPU; the display shows the running mean through a tone mapper and the sRGB curve.

<figure class="diagram">
<svg aria-label="Pinhole camera" class="dg" role="img" viewbox="0 0 640 230">
<line class="thin dash" x1="30" x2="610" y1="115" y2="115"></line>
<g class="thin"><line x1="90" x2="290" y1="115" y2="15"></line><line x1="90" x2="290" y1="115" y2="215"></line></g>
<path class="ln" d="M125.8,97.1 A40,40 0 0 1 125.8,132.9"></path>
<text class="muted" x="145" y="129">fov</text>
<line class="ln" x1="210" x2="210" y1="55" y2="175"></line>
<g class="ln" style="stroke-width: 1"><line x1="205" x2="215" y1="55" y2="55"></line><line x1="205" x2="215" y1="75" y2="75"></line><line x1="205" x2="215" y1="95" y2="95"></line><line x1="205" x2="215" y1="115" y2="115"></line><line x1="205" x2="215" y1="135" y2="135"></line><line x1="205" x2="215" y1="155" y2="155"></line><line x1="205" x2="215" y1="175" y2="175"></line></g>
<line class="acc" style="stroke-width: 4" x1="210" x2="210" y1="95" y2="115"></line>
<text text-anchor="middle" x="210" y="45">image plane</text>
<text class="muted" text-anchor="end" x="200" y="86">pixel</text>
<circle cx="585" cy="80" fill="var(--code)" r="25" stroke="var(--ink)"></circle>
<line class="acc" marker-end="url(#dg-arrow-acc)" style="stroke-width: 1.5" x1="90" x2="559" y1="115" y2="76"></line>
<circle cx="90" cy="115" fill="var(--ink)" r="3.5"></circle>
<text text-anchor="end" x="82" y="119">position</text>
<line class="ln" marker-end="url(#dg-arrow)" marker-start="url(#dg-arrow)" x1="92" x2="208" y1="195" y2="195"></line>
<text class="muted" text-anchor="middle" x="150" y="212">1</text>
</svg>
<figcaption>With <code>apertureRadius = 0</code> every ray starts at the camera position and passes through its pixel on an image plane at distance 1, sized by the vertical field of view, so the whole scene is sharp.</figcaption>
</figure>

<figure class="diagram">
<svg aria-label="Thin lens camera" class="dg" role="img" viewbox="0 0 640 230">
<line class="thin dash" x1="30" x2="610" y1="115" y2="115"></line>
<ellipse cx="150" cy="115" fill="var(--note)" rx="7" ry="60" stroke="var(--accent)"></ellipse>
<text text-anchor="middle" x="150" y="44">lens</text>
<line class="ln dash" x1="520" x2="520" y1="25" y2="185"></line>
<text text-anchor="middle" x="520" y="17">focus plane</text>
<g class="acc" style="stroke-width: 1.5">
<line x1="150" x2="520" y1="62" y2="60"></line><line x1="150" x2="520" y1="115" y2="60"></line><line x1="150" x2="520" y1="168" y2="60"></line>
</g>
<g fill="var(--accent)"><circle cx="150" cy="62" r="3"></circle><circle cx="150" cy="115" r="3"></circle><circle cx="150" cy="168" r="3"></circle></g>
<circle cx="520" cy="60" fill="var(--ink)" r="3.5"></circle>
<text class="muted" x="215" y="88">pinhole ray</text>
<line class="ln" marker-end="url(#dg-arrow)" marker-start="url(#dg-arrow)" x1="118" x2="118" y1="57" y2="113"></line>
<text text-anchor="end" x="110" y="90">apertureRadius</text>
<line class="ln" marker-end="url(#dg-arrow)" marker-start="url(#dg-arrow)" x1="152" x2="518" y1="205" y2="205"></line>
<text text-anchor="middle" x="335" y="199">focusDistance</text>
</svg>
<figcaption>A thin-lens ray starts at a point on the lens disk and aims at the point where the pinhole ray meets the focus plane, so only that plane is sharp.</figcaption>
</figure>

## Files

- `src/sensors/perspective.cuh`
- `src/films/hdrfilm.cuh`
- `src/films/bitmap.*`
- `src/render/tonemap.cuh`

## API

[`PerspectiveCamera`](../api/camera.md#api-PerspectiveCamera), [`HDRFilm`](../api/camera.md#api-HDRFilm), [`Bitmap`](../api/camera.md#api-Bitmap), [`TonemapType`](../api/camera.md#api-TonemapType), [`tonemap`](../api/camera.md#api-tonemap). All entries: [Camera, film and tone mapping API](../api/camera.md).

## Renders

**Thin lens.** Five spheres at increasing distance with the focus on the middle one and an aperture radius of 0.25: the spheres and the floor blur more the farther they are from the focal plane.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/thinlens_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/thinlens_ref.jpg"/>
</div>
<figcaption>Depth of field with the thin-lens camera. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
