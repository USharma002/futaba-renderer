# Scene loading

## Description

One loader reads both Nori and Mitsuba 3 XML. Each element's children are collected into a `PropertyList`, and a builder registered for the element's `type` turns it into a `Material` or `Emitter`. Unknown types fall back with a warning.

## Geometry

Vertices and faces are stored in shared arrays:

- A `Mesh` identifies a range in both arrays.
- A `MeshInstance` places a mesh in the world and selects its material, optional light and media. Several shapes can reuse one mesh.
- A `shapegroup` defines meshes once, and each `instance` adds one `MeshInstance` per shape in the group. Groups cannot be nested or contain area lights.

<figure class="diagram">
<svg aria-label="Class diagram of the scene objects" class="dg" role="img" style="max-width: 760px" viewBox="0 -45 765 677">
<rect class="cls" height="257" width="300" x="230" y="-37"></rect><rect class="hdr" height="22" width="300" x="230" y="-37"></rect>
<text class="label" text-anchor="middle" x="380" y="-21">LoadedScene</text>
<g class="code">
<text x="238" y="1">vertexPositions: vector&lt;Point3f&gt;</text>
<text x="238" y="16">vertexNormals: vector&lt;Vector3f&gt;</text>
<text x="238" y="31">vertexTexcoords: vector&lt;Point2f&gt;</text>
<text x="238" y="46">faces: vector&lt;Vector3i&gt;</text><text x="238" y="61">meshes: vector&lt;Mesh&gt;</text>
<text x="238" y="76">instances: vector&lt;MeshInstance&gt;</text><text x="238" y="91">materials: vector&lt;Material&gt;</text>
<text x="238" y="106">emitters: vector&lt;Emitter&gt;</text><text x="238" y="121">media: vector&lt;Medium&gt;</text>
<text x="238" y="136">densities: vector&lt;float&gt;</text><text x="238" y="151">blackbody: vector&lt;Color3f&gt;</text>
<text x="238" y="166">textures: vector&lt;Texture&gt;</text><text x="238" y="181">texels: vector&lt;uint32_t&gt;</text>
<text x="238" y="196">environmentId: int</text><text class="muted" x="238" y="211">camera, film, sampler, integrator…</text>
</g>
<rect class="cls" height="107" width="170" x="24" y="235"></rect><rect class="hdr" height="22" width="170" x="24" y="235"></rect>
<text class="label" text-anchor="middle" x="109" y="251">Mesh</text>
<g class="code">
<text x="32" y="273">vertexOffset: uint32_t</text>
<text x="32" y="288">vertexCount: uint32_t</text>
<text x="32" y="303">faceOffset: uint32_t</text>
<text x="32" y="318">faceCount: uint32_t</text>
<text x="32" y="333">bvhStart: uint32_t</text>
</g>
<rect class="cls" height="92" width="180" x="24" y="380"></rect><rect class="hdr" height="22" width="180" x="24" y="380"></rect>
<text class="label" text-anchor="middle" x="114" y="396">MeshBuffers</text>
<g class="code">
<text x="32" y="418">vertexPositions: Point3f*</text>
<text x="32" y="433">vertexNormals: Vector3f*</text>
<text x="32" y="448">vertexTexcoords: Point2f*</text>
<text x="32" y="463">faces: Vector3i*</text>
</g>
<rect class="cls" height="122" width="210" x="240" y="250"></rect><rect class="hdr" height="22" width="210" x="240" y="250"></rect>
<text class="label" text-anchor="middle" x="345" y="266">MeshInstance</text>
<g class="code"><text x="248" y="288">meshId: uint32_t</text><text x="248" y="303">materialId: int</text><text x="248" y="318">emitterId: int</text><text x="248" y="333">medium: MediumInterface</text><text x="248" y="348">toWorld: Matrix4f</text><text x="248" y="363">toObject: Matrix4f</text></g>
<rect class="cls" height="152" width="220" x="530" y="250"></rect><rect class="hdr" height="22" width="220" x="530" y="250"></rect>
<text class="label" text-anchor="middle" x="640" y="266">Material</text>
<g class="code"><text x="538" y="288">type: BSDFType</text><text x="538" y="303">albedo: Color3f</text><text x="538" y="318">specularReflectance: Color3f</text><text x="538" y="333">intIOR, extIOR: float</text><text x="538" y="348">eta, k: Color3f</text><text x="538" y="363">alphaU, alphaV: float</text><text x="538" y="378">albedoTex, specularTex: int</text><text x="538" y="393">normalTex, bumpTex: int</text></g>
<rect class="cls" height="107" width="210" x="240" y="430"></rect><rect class="hdr" height="22" width="210" x="240" y="430"></rect>
<text class="label" text-anchor="middle" x="345" y="446">Emitter</text>
<g class="code"><text x="248" y="468">type: EmitterType</text><text x="248" y="483">area: AreaEmitter</text><text x="248" y="498">envmap: EnvmapEmitter</text><text x="248" y="513">point: PointLightEmitter</text><text x="248" y="528">spot: SpotLightEmitter</text></g>
<rect class="cls" height="107" width="220" x="530" y="440"></rect><rect class="hdr" height="22" width="220" x="530" y="440"></rect>
<text class="label" text-anchor="middle" x="640" y="456">Texture</text>
<g class="code"><text x="538" y="478">type: TextureType</text><text x="538" y="493">format: TexelFormat</text><text x="538" y="508">wrap: WrapMode</text><text x="538" y="523">offset: uint32_t</text><text x="538" y="538">width, height: int</text></g>
<rect class="cls" height="122" width="180" x="24" y="500"></rect><rect class="hdr" height="22" width="180" x="24" y="500"></rect>
<text class="label" text-anchor="middle" x="114" y="516">Medium</text>
<g class="code"><text x="32" y="538">type: MediumType</text><text x="32" y="553">sigma_a, sigma_s: Color3f</text><text x="32" y="568">phase: PhaseFunction</text><text x="32" y="583">grid: DensityGrid</text><text x="32" y="598">majorants: MajorantGrid</text><text x="32" y="613">emission: BlackbodyEmission</text></g>
<g class="ln" marker-end="url(#dg-arrow)" style="stroke-width: 1.2">
<line x1="240" x2="196" y1="284" y2="284"></line>
<line x1="109" x2="109" y1="342" y2="378"></line>
<line x1="450" x2="528" y1="284" y2="284"></line>
<line x1="300" x2="300" y1="372" y2="428"></line>
<line x1="400" x2="400" y1="430" y2="374"></line>
<line x1="640" x2="640" y1="402" y2="438"></line>
<line x1="450" x2="528" y1="490" y2="490"></line>
<polyline points="240,360 220,360 220,530 206,530"></polyline>
<polyline points="750,470 756,470 756,181 532,181"></polyline>
<polyline points="24,600 6,600 6,132 228,132"></polyline>
<polyline points="24,580 14,580 14,147 228,147"></polyline>
</g>
<g class="code small">
<text text-anchor="middle" x="218" y="278">meshId</text>
<text x="116" y="364">mesh ranges</text>
<text text-anchor="middle" x="489" y="278">materialId</text>
<text text-anchor="end" x="294" y="404">emitterId</text>
<text x="406" y="404">area.instanceId</text>
<text x="646" y="424">…Tex</text>
<text text-anchor="middle" x="489" y="484">textureId</text>
<text text-anchor="middle" transform="rotate(-90 232 455)" x="232" y="455">medium.inside, .outside</text>
<text x="545" y="175">offset</text>
<text x="30" y="126">grid.offset</text>
<text x="30" y="161">emission.tableOffset</text>
</g>
</svg>
<figcaption>Selected fields of <code>LoadedScene</code> and the objects it stores. Arrows show array indices and offsets. Optional IDs use −1 for no reference. <code>MeshBuffers</code> provides a read-only view of the geometry arrays. Each face stores three local indices that <code>Mesh::triangle()</code> adds to <code>vertexOffset</code>.</figcaption>
</figure>

## Supported elements

### Shapes

`<shape>`, or `<mesh>` in Nori:

| Type | Parameters |
|---|---|
| `obj`, `ply` | `filename` |
| `gltf` | `filename` of a `.gltf` or `.glb`, see [glTF](#gltf) |
| `rectangle`, `cube`, `disk` | |
| `sphere` | `center`, `radius` |
| `cylinder` | `p0`, `p1`, `radius` |
| `shapegroup` | An `id`, and the shapes inside |
| `instance` | A `<ref>` to a group, `to_world` |

All shapes accept `to_world` (or `toWorld`). Except for `gltf`, they also accept `flip_normals` and `face_normals`, and their children are a `<bsdf>` or `<ref>`, and an `<emitter type="area">`.

### glTF

```xml
<shape type="gltf">
    <string name="filename" value="model.glb"/>
    <transform name="to_world">
        <scale value="2"/>
    </transform>
</shape>
```

This loads every mesh of the file's scene with its own material. The camera, sky and integrator still come from the XML. It can also be used inside a `shapegroup`.

| glTF | Futaba |
|---|---|
| Nodes | Instances; a mesh used by several nodes is stored once |
| Base colour, metallic, roughness | [Disney principled](../bsdfs/principled.md), with the packed map split into its channels |
| Normal texture | [Normal map](normalmap.md) |
| Alpha mask and blend | [Opacity mask](../bsdfs/mask.md) |
| Emission | Area lights |
| `KHR_materials_transmission`, `KHR_materials_ior` | `spec_trans` and `eta`, always as solid glass |
| `KHR_materials_clearcoat` | `clearcoat` and `clearcoat_gloss` |
| `KHR_texture_transform` | The texture's uv transform |

Animation, skinning, vertex colours, lights, cameras, a second uv set and stored tangents are not read. Files that need Draco, meshopt or KTX2 compression are refused.

### Emitters

`<emitter>`, see [Emitters](../emitters/index.md):

| Type | Where | Parameters |
|---|---|---|
| `area` | In a shape | `radiance` (colour or texture), `two_sided` |
| `point` | Top level | `intensity`, `position` or `to_world` |
| `spot` | Top level | `intensity`, `cutoff_angle`, `beam_width`, `to_world` |
| `envmap` | Top level | `filename`, `scale`, `to_world` |
| `constant` | Top level | `radiance` |

### Materials and textures

| Element | Type | Parameters |
|---|---|---|
| `<bsdf>` | A model | On its page, see [BSDFs](../bsdfs/index.md) |
| `<bsdf>` | `twosided` | |
| `<bsdf>` | `mask` | `opacity` |
| `<bsdf>` | `normalmap`, `bumpmap` | A texture; `scale` for `bumpmap` |
| `<texture>` | `bitmap` | `filename`, `raw`, `filter_type`, `wrap_mode`, `to_uv` |
| `<texture>` | `checkerboard` | `color0`, `color1`, `to_uv` |

### Media

| Element | Type | Parameters |
|---|---|---|
| `<medium>` | `homogeneous` | `sigma_t`, `albedo`, `scale` |
| `<medium>` | `heterogeneous` | `albedo`, `scale`, `<volume>` grids; see [Heterogeneous medium](../media/heterogeneous.md) |
| `<phase>` | `isotropic` | |
| `<phase>` | `hg` | `g` |

A `<medium>` stands at the top level with an `id`, or in a shape as `interior` or `exterior`.

### Camera

`<sensor>`, or `<camera>` in Nori, of type `perspective` or `thinlens`:

| Parameter | Meaning |
|---|---|
| `fov` or `focal_length` | Field of view |
| `fov_axis` | `x`, `y`, `diagonal`, `smaller` or `larger` |
| `aperture_radius`, `focus_distance` | Thin lens |
| `to_world` | Position and orientation |
| `<film>` | `width`, `height` |
| `<sampler>` | `sample_count`; any type |

### Integrator

`<integrator>` takes `max_depth` and `rr_depth`. Its type is any name starting with `path` or `volpath`, or that of a [debug integrator](../integrators/debug.md).

### Transforms

`<transform>` holds `translate`, `scale`, `rotate`, `matrix` and `lookat`, applied in order.

## Files

- `src/parser/scene_loader.h`
- `src/parser/scene_loader.cpp`
- `src/parser/scene_parser.*`
- `src/parser/scene_parser_shapes.cpp`
- `src/parser/scene_parser_textures.cpp`
- `src/parser/scene_parser_media.cpp`
- `src/parser/scene_parser_gltf.cpp`
- `src/parser/text_reader.h`
- `src/parser/xml_reader.*`
- `src/scene/scene_upload.cpp`
- `src/parser/proplist.h`
- `src/parser/material_builders.h`
- `src/parser/emitter_builders.h`
- `src/parser/shape_builders.h`
- `src/parser/obj_loader.*`
- `src/parser/ply_loader.*`
- `src/parser/gltf_loader.*`
- `src/parser/image_loader.*`
- `src/parser/nvdb_loader.*`

## API

[`loadScene`](../api/scene-loading.md#api-loadScene), [`printSceneInfo`](../api/scene-loading.md#api-printSceneInfo), [`LoadedScene`](../api/scene-loading.md#api-LoadedScene), [`PropertyList`](../api/scene-loading.md#api-PropertyList), [`makeMaterial`](../api/scene-loading.md#api-makeMaterial), [`makeEmitter`](../api/scene-loading.md#api-makeEmitter), [`makeBuiltinShape`](../api/scene-loading.md#api-makeBuiltinShape), [`flipNormals`](../api/scene-loading.md#api-flipNormals), [`loadOBJ`](../api/scene-loading.md#api-loadOBJ), [`loadPLY`](../api/scene-loading.md#api-loadPLY), [`loadGLTF`](../api/scene-loading.md#api-loadGLTF), [`OBJMesh`](../api/scene-loading.md#api-OBJMesh), [`loadImage`](../api/scene-loading.md#api-loadImage).

All entries: [Scene loading API](../api/scene-loading.md).
