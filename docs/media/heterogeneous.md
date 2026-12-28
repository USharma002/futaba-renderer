# Heterogeneous medium

## Description

A heterogeneous medium scales its coefficients by a density \(d(p)\) that varies through space:

$$
\sigma_a(p) = \sigma_a\,d(p), \qquad \sigma_s(p) = \sigma_s\,d(p)
$$

The coefficients per unit density come from Mitsuba 3's parameters:

$$
\begin{aligned}
\sigma_s &= \text{albedo} \cdot \text{scale} \\
\sigma_a &= (1 - \text{albedo}) \cdot \text{scale}
\end{aligned}
$$

The density is a float grid from a NanoVDB file (`.nvdb`), read with trilinear filtering. The medium fills the inside of a boundary shape with a [null BSDF](../bsdfs/null.md).

## Majorant grid

A majorant grid holds the largest density in each block of voxels. A ray gets a tight majorant \(\bar\sigma\) in each block it crosses and skips the empty ones; see the [volumetric path tracer](../integrators/volpath.md).

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 640 392" aria-label="A ray crosses a grid. Below it, a stepped blue majorant bounds the black extinction curve. Each red circle marks the same sampled distance in both views. Empty blocks have zero majorant and no samples.">
  <g fill="var(--accent)">
    <path opacity=".12" d="M130 20 h50 v50 h-50 Z M230 20 h50 v50 h-50 Z M80 70 h50 v50 h-50 Z M280 70 h50 v50 h-50 Z M130 170 h100 v50 h-100 Z"/>
    <path opacity=".24" d="M180 20 h50 v50 h-50 Z M80 120 h50 v50 h-50 Z M230 120 h50 v50 h-50 Z"/>
    <path opacity=".36" d="M130 70 h50 v50 h-50 Z M230 70 h50 v50 h-50 Z M180 120 h50 v50 h-50 Z"/>
    <path opacity=".48" d="M180 70 h50 v50 h-50 Z M130 120 h50 v50 h-50 Z"/>
  </g>
  <path class="thin" style="stroke: var(--dim)" d="M30 20 H430 V220 H30 Z M80 20 V220 M130 20 V220 M180 20 V220 M230 20 V220 M280 20 V220 M330 20 V220 M380 20 V220 M30 70 H430 M30 120 H430 M30 170 H430"/>
  <path class="ln dash" d="M11 204.3 L30 197.5 M430 54.6 L474 38.9" marker-end="url(#dg-arrow)"/>
  <path class="ln" style="stroke-width: 2" d="M30 197.5 L430 54.6"/>
  <path class="thin dash" d="M107 170 V351 M130 161.8 V351 M180 143.9 V351 M230 126.1 V351 M247 120 V351 M280 108.2 V351 M330 90.4 V351"/>
  <g class="ln" marker-end="url(#dg-arrow)">
    <path d="M30 351 V237"/>
    <path d="M30 351 H445"/>
  </g>
  <path class="acc" d="M30 351 H107 V301 H130 V251 H180 V276 H230 V301 H247 V276 H280 V326 H330 V351 H430"/>
  <path class="ln" d="M107 351 C111 351 114 343 118 337
    C126 325 131 319 141 303 C144 298 146 296 149 293
    C157 285 163 256 172 275 C174 279 176 285 178 289
    C188 309 198 319 209 308 C220 297 224 316 234 330
    C245 345 252 309 262 296 C274 280 275 342 290 342
    C296 342 299 334 303 334 C315 334 317 351 330 351"/>
  <text text-anchor="middle" x="230" y="378">Distance along the ray</text>
  <g fill="var(--page)" stroke="var(--warn)" stroke-width="1.5">
    <circle cx="118" cy="166.07" r="3.5"/>
    <circle cx="141" cy="157.86" r="3.5"/>
    <circle cx="149" cy="155.00" r="3.5"/>
    <circle cx="172" cy="146.79" r="3.5"/>
    <circle cx="178" cy="144.64" r="3.5"/>
    <circle cx="209" cy="133.57" r="3.5"/>
    <circle cx="234" cy="124.64" r="3.5"/>
    <circle cx="262" cy="114.64" r="3.5"/>
    <circle cx="303" cy="100.00" r="3.5"/>
    <circle cx="118" cy="337" r="3.5"/>
    <circle cx="141" cy="303" r="3.5"/>
    <circle cx="149" cy="293" r="3.5"/>
    <circle cx="172" cy="275" r="3.5"/>
    <circle cx="178" cy="289" r="3.5"/>
    <circle cx="209" cy="308" r="3.5"/>
    <circle cx="234" cy="330" r="3.5"/>
    <circle cx="262" cy="296" r="3.5"/>
    <circle cx="303" cy="334" r="3.5"/>
    <circle cx="468" cy="169" r="3.5"/>
  </g>
  <rect x="460" y="70" width="16" height="16" fill="var(--accent)" opacity=".48"/>
  <rect x="460" y="98" width="16" height="16" fill="var(--accent)" opacity=".12"/>
  <rect x="460" y="126" width="16" height="16" fill="var(--page)" stroke="var(--dim)"/>
  <text x="486" y="83">Higher majorant</text>
  <text x="486" y="111">Lower majorant</text>
  <text x="486" y="139">Empty block — skipped</text>
  <text x="486" y="173">Tentative collision</text>
  <path class="acc" d="M458 278 H478"/>
  <path class="ln" d="M458 308 H478"/>
  <text x="486" y="282">Majorant <tspan class="m">σ̄</tspan></text>
  <text x="486" y="312">Extinction <tspan class="m">σₜ</tspan></text>
</svg>
<figcaption>Each blue step bounds the extinction along one block of the ray. Red circles mark the same sampled distances in both views. A higher bound produces more samples on average. Empty blocks need none.</figcaption>
</figure>

## Blackbody emission

A volume named `temperature` makes the medium glow, as in pbrt-v4:

$$
L_e(p) = s\,B\bigl(k\,(T(p) - T_0)\bigr)
$$

- \(B\) is Planck's spectrum, normalised to 1 at its peak and converted to linear sRGB.
- \(s\), \(k\) and \(T_0\) are the emission scale, temperature scale and temperature offset below.

At every tentative collision, delta tracking adds

$$
\beta\,\frac{\sigma_a(p)}{\bar\sigma}\,L_e(p)
$$

where \(\beta\) is the throughput.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `albedo` | float or colour | 0.75 | Single-scattering albedo \(\sigma_s / \sigma_t\) |
| `scale` | float | 1 | Extinction per unit density |
| `emission_scale` | float | 1 | \(s\); pbrt's `Lescale` |
| `temperature_offset` | float | 0 | \(T_0\); pbrt's `temperatureoffset` or `temperaturecutoff` |
| `temperature_scale` | float | 1 | \(k\); pbrt's `temperaturescale` |
| `<phase>` | child | isotropic | [Phase function](../phase/index.md) |

The grids are `<volume type="gridvolume">` children: `sigma_t` for the density, and an optional `temperature`. Each takes:

| Name | Type | Default | Meaning |
|---|---|---|---|
| `filename` | string |  | NanoVDB file |
| `grid` | string | `density` or `temperature` | Name of a float grid in the file |
| `to_world` | transform | identity | Applied on top of the file's own placement |

!!! note

    The NanoVDB file already places the grid in world space. In Mitsuba, `to_world` places a unit cube instead.

## Example

```xml
<medium type="heterogeneous" id="cloud">
    <volume name="sigma_t" type="gridvolume">
        <string name="filename" value="wdas_cloud_quarter.nvdb"/>
    </volume>
    <rgb name="albedo" value="1, 1, 1"/>
    <float name="scale" value="4"/>
</medium>
```

Three scenes set up pbrt-v4's volumes:

- `scenes/disney-cloud`: the Walt Disney Animation Studios cloud
- `scenes/bunny-cloud`: the Stanford bunny as a cloud
- `scenes/explosion`: an explosion with a temperature grid

## Files

- `src/medium/grid_medium.cuh`
- `src/medium/density_grid.cuh`
- `src/medium/majorant_grid.cuh`
- `src/medium/grid_texture.cuh`
- `src/medium/blackbody_emission.cuh`
- `src/parser/nvdb_loader.*`
- `src/medium/blackbody.*`
- `src/parser/scene_parser_media.cpp` (`parseMedium`, `parseGridVolume`, `parseBlackbodyEmission`)
- `ext/nanovdb/NanoVDB.h`

## API

[`GridMedium`](../api/media.md#api-GridMedium), [`DensityGrid`](../api/media.md#api-DensityGrid), [`MajorantGrid`](../api/media.md#api-MajorantGrid), [`MajorantIterator`](../api/media.md#api-MajorantIterator), [`BlackbodyEmission`](../api/media.md#api-BlackbodyEmission), [`loadNanoVDB`](../api/scene-loading.md#api-loadNanoVDB), [`blackbodyColour`](../api/scene-loading.md#api-blackbodyColour).

All entries: [Participating media API](../api/media.md).

## Renders

<figure>
<img alt="Futaba" src="../images/disney_cloud.jpg"/>
<figcaption>The Walt Disney Animation Studios cloud at quarter resolution in pbrt-v4's scene. Cloud © 2017 Disney Enterprises, Inc., <a href="http://creativecommons.org/licenses/by-sa/3.0/">CC BY-SA 3.0</a>.</figcaption>
</figure>
