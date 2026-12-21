# Debug integrators

## Description

Single-bounce integrators for inspecting a scene. All have the same `sample(ray, scene, sampler)` interface as `Path`.

| Name | Struct | Output |
|---|---|---|
| `normals` | `Normals` | Shading normal mapped to colour |
| `albedo` | `Albedo` | `Scene::albedo()` at the first hit |
| `depth` | `Depth` | \(1/t\) of the first hit |
| `ao` | `AO` | Ambient occlusion, one uniform hemisphere ray per sample |
| `phong` | `Phong` | Phong shading under a fixed directional light |
| `primitives` | `Primitives` | A colour per triangle |
| `heatmap` | `Heatmap` | Nodes of the software TLAS and BLAS visited by the primary ray, on a log scale |

## Ambient occlusion

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 220" aria-label="Uniform hemisphere samples from a surface point. Visible rays contribute a cosine-weighted value and rays that hit an obstacle contribute zero.">
  <path class="thin dash" d="M85 187 A165 165 0 0 1 415 187"/>
  <rect class="hdr" x="343" y="73" width="75" height="114"/>
  <path class="ln" d="M24 187 H536"/>
  <path class="ln dash" d="M250 187 V21" marker-end="url(#dg-arrow)"/>
  <text class="m" x="259" y="22">n</text>
  <g class="acc" marker-end="url(#dg-arrow-acc)">
    <path d="M250 187 L99 125"/>
    <path d="M250 187 L156 54"/>
    <path d="M250 187 L297 31"/>
  </g>
  <g class="ln" marker-end="url(#dg-arrow)">
    <path d="M250 187 L343 94"/>
    <path d="M250 187 L343 161"/>
  </g>
  <path class="ln" d="M224 150 A45 45 0 0 1 250 142"/>
  <text class="m" x="226" y="132">θ</text>
  <text x="64" y="66">Visible</text>
  <text x="380" y="134" text-anchor="middle">Blocked</text>
  <circle cx="250" cy="187" r="3.5"/>
  <text x="250" y="208" text-anchor="middle">First surface hit</text>
</svg>
<figcaption>Each camera sample tests one direction drawn uniformly over the shading hemisphere. A blocked ray contributes zero. A visible ray contributes \(2\cos\theta\) after accounting for the uniform sampling density. Several samples are shown together.</figcaption>
</figure>

## Files

- `src/integrator/normals.cuh`
- `src/integrator/albedo.cuh`
- `src/integrator/depth.cuh`
- `src/integrator/ao.cuh`
- `src/integrator/phong.cuh`
- `src/integrator/primitives.cuh`
- `src/integrator/heatmap.cuh`

<figure>
<div class="switch">
<img alt="path" src="../images/integrator_path.jpg"/>
<img alt="normals" src="../images/integrator_normals.jpg"/>
<img alt="albedo" src="../images/integrator_albedo.jpg"/>
<img alt="ao" src="../images/integrator_ao.jpg"/>
<img alt="depth" src="../images/integrator_depth.jpg"/>
<img alt="heatmap" src="../images/integrator_heatmap.jpg"/>
<img alt="phong" src="../images/integrator_phong.jpg"/>
<img alt="primitives" src="../images/integrator_primitives.jpg"/>
</div>
<figcaption>The glass dragon scene with each integrator. Select one above the image.</figcaption>
</figure>
