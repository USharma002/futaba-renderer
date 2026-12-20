# Mirror

## Description

Nori's ideal mirror reflects every ray about the normal, \(\omega_i = (-\omega_{o,x}, -\omega_{o,y}, \omega_{o,z})\) in the local frame, with weight equal to the albedo and no Fresnel term. It is a delta lobe: `eval` and `pdf` return 0 and only `sample` produces light. In Mitsuba it corresponds to `conductor` with `material` set to `none`, which is what the comparison uses.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `albedo` | colour | 1 | Tint of the reflection |

## Files

- `src/bsdfs/mirror.cuh`

## API

[`Mirror`](../api/bsdf.md#api-BSDF-models). All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_mirror_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_mirror_ref.jpg"/>
</div>
<figcaption>Mirror. Left: Futaba, right: Mitsuba 3 (conductor, material none).</figcaption>
</figure>
