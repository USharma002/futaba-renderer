# Textures

## Description

A texture is a bitmap (PNG, JPG, BMP, TGA, HDR, EXR) or a procedural checkerboard. It can replace

- a BSDF's diffuse reflectance, specular reflectance or transmittance,
- its roughness `alpha`, read raw,
- the opacity of a [mask](../bsdfs/mask.md).

## Lookup

A `to_uv` transform is applied to the coordinates. As in Mitsuba, uv (0, 0) is the top-left corner of an image.

| Setting | Choices |
|---|---|
| Wrapping | Repeat, mirror or clamp |
| Filtering | Bilinear or nearest |

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 520 232" aria-label="At the same sample position, nearest filtering selects the upper left texel. Bilinear filtering weights the four centers by 45, 15, 30 and 10 percent in reading order.">
  <g text-anchor="middle" class="label">
    <text x="130" y="19">Nearest</text>
    <text x="390" y="19">Bilinear</text>
  </g>
  <g id="texel-grid">
    <rect fill="var(--page)" stroke="var(--ink)" stroke-width="1.2" x="40" y="34" width="180" height="180"/>
    <path fill="none" stroke="var(--line)" d="M130 34 V214 M40 124 H220"/>
    <circle cx="85" cy="79" r="3"/>
    <circle cx="175" cy="79" r="3"/>
    <circle cx="85" cy="169" r="3"/>
    <circle cx="175" cy="169" r="3"/>
  </g>
  <use href="#texel-grid" x="260"/>
  <path fill="var(--accent)" opacity=".18" d="M40 34 h90 v90 h-90 Z"/>
  <path class="acc dash" d="M345 79 H435 V169 H345 Z"/>
  <path class="acc" d="M85 79 L107.5 115 M345 79 L367.5 115 L435 79 M345 169 L367.5 115 L435 169"/>
  <g fill="var(--warn)" stroke="var(--page)" stroke-width="1.5">
    <circle cx="107.5" cy="115" r="5"/>
    <circle cx="367.5" cy="115" r="5"/>
  </g>
  <g text-anchor="middle">
    <text x="85" y="64">100%</text>
    <text x="345" y="64">45%</text>
    <text x="435" y="64">15%</text>
    <text x="345" y="193">30%</text>
    <text x="435" y="193">10%</text>
  </g>
</svg>
<figcaption>The red point is a quarter of the way right and 40% down from the top-left texel center to the opposite center. Bilinear filtering gives the top-left texel 75% of the horizontal weight and 60% of the vertical weight, for a combined 45%.</figcaption>
</figure>

## Normal and bump maps

The `normalmap` and `bumpmap` wrappers read a texture to change the shading frame before the BSDF is built. See [Normal map](normalmap.md) and [Bump map](bumpmap.md).

## Files

- `src/textures/texture.cuh`
- `src/textures/image_texture.cuh` (CUDA texture objects)
- `src/parser/image_loader.*`
- `src/parser/scene_parser_textures.cpp` (`parseTexture`)
- `src/parser/scene_parser.cpp` (`setBsdfTexture`)

## API

[`Texture`](../api/textures.md#api-Texture), [`TexelFormat`](../api/textures.md#api-TexelFormat), [`evalTexture`](../api/textures.md#api-evalTexture), [`decodeTexel`](../api/textures.md#api-decodeTexel).

All entries: [Textures API](../api/textures.md).

## Renders

**Wrapping and filtering.** Left to right: repeat, mirror and clamp wrapping, then an 8×8 image with nearest filtering.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/textures_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/textures_ref.jpg"/>
</div>
<figcaption>Bitmap and checkerboard textures. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

**Roughness maps.** An `alpha` texture sets the microfacet roughness at each point. Here eight stripes run from alpha 0.02 to 0.6 on a GGX gold conductor.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_alpha_texture_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_alpha_texture_ref.jpg"/>
</div>
<figcaption>Rough gold with a striped alpha texture. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
