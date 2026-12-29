# Scene loading API

## **futaba::loadScene**(xmlPath, out, error) → bool <span class="src">parser/scene_loader.h</span> { #api-loadScene .api data-toc-label="loadScene" }

- **Parameter** `xmlPath` (std::string): Nori or Mitsuba 3 XML file
- **Parameter** `out` ([LoadedScene](#api-LoadedScene)&): Receives the scene
- **Parameter** `error` (std::string&): Receives the reason on failure, with the line in the XML file
- **Returns** → bool: True on success. Problems that do not stop loading are added to out.warnings.

## **futaba::printSceneInfo**(scene, xmlPath, loadMs, lightSampler) <span class="src">parser/scene_loader.h</span> { #api-printSceneInfo .api data-toc-label="printSceneInfo" }

Prints a summary of the scene and its warnings to stdout.

- **Parameter** `scene` ([LoadedScene](#api-LoadedScene))
- **Parameter** `xmlPath` (std::string)
- **Parameter** `loadMs` (double): Load time to report
- **Parameter** `lightSampler` (LightSamplerType): Light sampler to report

## *struct* futaba::**LoadedScene** <span class="src">parser/scene_loader.h</span> { #api-LoadedScene .api data-toc-label="LoadedScene" }

Host-side result of loading a scene file.

*field* **vertexPositions, vertexNormals, vertexTexcoords, faces** : std::vector
:   Vertices and faces of all meshes, in object space, grouped by mesh; faces hold vertex indices local to the mesh

*field* **meshes** : std::vector&lt;[Mesh](gpu-scene.md#api-Mesh)>
:   Indexed by MeshInstance::meshId

*field* **instances** : std::vector&lt;[MeshInstance](gpu-scene.md#api-MeshInstance)>
:   Placed meshes; every shape is one

*field* **materials** : std::vector&lt;[Material](bsdf.md#api-Material)>
:   Indexed by MeshInstance::materialId

*field* **emitters** : std::vector&lt;[Emitter](emitters.md#api-Emitter)>
:   Indexed by MeshInstance::emitterId

*field* **textures** : std::vector&lt;[Texture](textures.md#api-Texture)>
:   Indexed by Material texture ids, AreaEmitter::textureId and EnvmapEmitter::textureId

*field* **texels** : std::vector&lt;uint32_t>
:   Pixels of all bitmap textures

*field* **environmentId** : int
:   Emitter index of the environment light, or −1

*field* **media** : std::vector&lt;[Medium](media.md#api-Medium)>
:   Indexed by MediumInterface

*field* **densities** : std::vector&lt;float>
:   Voxels of all grid media; see [DensityGrid](media.md#api-DensityGrid)

*field* **blackbody** : std::vector&lt;[Color3f](math.md#api-Vector3)>
:   Colour tables of emissive grid media; see [BlackbodyEmission](media.md#api-BlackbodyEmission)

**renderedTriangleCount**() → size_t
:   - **Returns** → size_t: Triangles summed over all instances, as opposed to faces.size(), the stored ones

*field* **hasCamera, camOrigin, camTarget, camUp**
:   Camera placement, if the file has one

*field* **camFov** : float
:   Vertical field of view in degrees

*field* **camAperture, camFocusDistance** : float
:   Thin lens; aperture 0 is a pinhole

*field* **filmWidth, filmHeight** : int
:   Image size

*field* **sampleCount, maxDepth, rrDepth** : int
:   From &lt;sampler> and &lt;integrator>; 0 if not given, max depth −1 is unlimited

*field* **integrator** : std::string
:   Integrator type; empty if not given

*field* **warnings** : std::vector&lt;std::string>
:   Non-fatal problems

**upload**(scene)
:   Copies everything to the GPU and builds the light distributions and acceleration structures.

    - **Parameter** `scene` ([Scene](gpu-scene.md#api-Scene)&): Destination

## *class* futaba::**PropertyList** <span class="src">parser/proplist.h</span> { #api-PropertyList .api data-toc-label="PropertyList" }

Named values read from the children of an XML element, e.g. `<float name="int_ior" value="1.5"/>`. Supported types: boolean, integer, float, string, color (also rgb and spectrum), point, vector.

**setFloat, setInteger, setBoolean, setString, setColor, setPoint, setVector**(name, value)
:   - **Parameter** `name` (std::string)
    - **Parameter** `value`

**getFloat, getInteger, getBoolean, getString, getColor, getPoint, getVector**(name)
:   - **Parameter** `name` (std::string)
    - **Returns**: The value; throws if it is missing or has another type

**getFloat, ...**(name, def)
:   - **Parameter** `name` (std::string)
    - **Parameter** `def`: Default
    - **Returns**: The value, or def if it is missing

**has**(name) → bool
:   - **Parameter** `name` (std::string)

**isString**(name) → bool
:   - **Parameter** `name` (std::string)
    - **Returns** → bool: True if the value is a string, e.g. a named IOR

## **futaba::makeMaterial**(type, props, warnings) → [Material](bsdf.md#api-Material) <span class="src">parser/material_builders.h</span> { #api-makeMaterial .api data-toc-label="makeMaterial" }

- **Parameter** `type` (std::string): XML BSDF type
- **Parameter** `props` ([PropertyList](#api-PropertyList)): Its parameters
- **Parameter** `warnings` (std::vector&lt;std::string>&)
- **Returns** → [Material](bsdf.md#api-Material): The material; diffuse with a warning for unknown types

## **futaba::makeEmitter**(type, props, toWorld, out, warnings) → bool <span class="src">parser/emitter_builders.h</span> { #api-makeEmitter .api data-toc-label="makeEmitter" }

- **Parameter** `type` (std::string): XML emitter type
- **Parameter** `props` ([PropertyList](#api-PropertyList))
- **Parameter** `toWorld` ([Matrix4f](math.md#api-Matrix4f))
- **Parameter** `out` ([Emitter](emitters.md#api-Emitter)&): Result
- **Parameter** `warnings` (std::vector&lt;std::string>&)
- **Returns** → bool: False, with a warning, for unsupported types

## **futaba::makeBuiltinShape**(type, props) → [OBJMesh](#api-OBJMesh) <span class="src">parser/shape_builders.h</span> { #api-makeBuiltinShape .api data-toc-label="makeBuiltinShape" }

- **Parameter** `type` (std::string): rectangle, cube, sphere, disk or cylinder
- **Parameter** `props` ([PropertyList](#api-PropertyList)): Shape parameters
- **Returns** → [OBJMesh](#api-OBJMesh): Triangulated shape in object space, with normals and UVs

## **futaba::flipNormals**(mesh) <span class="src">parser/shape_builders.h</span> { #api-flipNormals .api data-toc-label="flipNormals" }

Reverses winding and normals (Mitsuba's flip_normals).

- **Parameter** `mesh` ([OBJMesh](#api-OBJMesh)&)

## **futaba::loadOBJ**(path) → [OBJMesh](#api-OBJMesh) <span class="src">parser/obj_loader.h</span> { #api-loadOBJ .api data-toc-label="loadOBJ" }

- **Parameter** `path` (std::string)
- **Returns** → [OBJMesh](#api-OBJMesh): Triangulated mesh. Accepts v, v/vt, v//vn, v/vt/vn and negative indices.

## **futaba::loadNanoVDB**(path, gridName) → [DenseVolume](#api-DenseVolume) <span class="src">parser/nvdb_loader.h</span> { #api-loadNanoVDB .api data-toc-label="loadNanoVDB" }

Reads the named grid of a NanoVDB file, searching every segment, uncompressed or zip-compressed, and resamples it to a dense array over its index bounding box. Float grids only; throws on failure.

- **Parameter** `path` (const std::string&)
- **Parameter** `gridName` (const std::string&): Name of the grid, e.g. density or temperature
- **Returns** → [DenseVolume](#api-DenseVolume)

## *struct* futaba::**DenseVolume** <span class="src">parser/nvdb_loader.h</span> { #api-DenseVolume .api data-toc-label="DenseVolume" }

A grid read from a file, before it is placed in LoadedScene::densities.

*field* **resolution** : [Vector3i](math.md#api-Vector3)
:   

*field* **gridToWorld** : [Matrix4f](math.md#api-Matrix4f)
:   Grid space as in [DensityGrid](media.md#api-DensityGrid) to the file's world space

*field* **values** : std::vector&lt;float>
:   x fastest, then y, then z

## **futaba::blackbodyColour**(kelvin) → [Color3f](math.md#api-Vector3) <span class="src">medium/blackbody.h</span> { #api-blackbodyColour .api data-toc-label="blackbodyColour" }

Linear sRGB colour of a blackbody normalised to 1 at its peak, as in pbrt-v4's BlackbodySpectrum; see [Heterogeneous medium](../media/heterogeneous.md). Colours outside the sRGB gamut are clipped.

- **Parameter** `kelvin` (float): Temperature
- **Returns** → [Color3f](math.md#api-Vector3): 0 for temperatures at or below 0

## **futaba::loadPLY**(path) → [OBJMesh](#api-OBJMesh) <span class="src">parser/ply_loader.h</span> { #api-loadPLY .api data-toc-label="loadPLY" }

- **Parameter** `path` (std::string)
- **Returns** → [OBJMesh](#api-OBJMesh): Mesh from an ASCII or binary little-endian PLY

## **futaba::loadGLTF**(path, out) → GLTFScene <span class="src">parser/gltf_loader.h</span> { #api-loadGLTF .api data-toc-label="loadGLTF" }

Reads a [glTF](../features/scene-loading.md#gltf) file and appends its textures and warnings to `out`. Throws on failure.

- **Parameter** `path` (std::string): A .gltf or .glb file
- **Parameter** `out` ([LoadedScene](#api-LoadedScene)&)
- **Returns** → GLTFScene: The meshes, the materials, and the parts that place a mesh with a material

## *struct* futaba::**OBJMesh** <span class="src">parser/obj_loader.h</span> { #api-OBJMesh .api data-toc-label="OBJMesh" }

Indexed triangle mesh as read from a file.

*field* **positions** : std::vector&lt;[Point3f](math.md#api-Point3)>
:   

*field* **normals** : std::vector&lt;[Vector3f](math.md#api-Vector3)>
:   

*field* **texcoords** : std::vector&lt;[Point2f](math.md#api-Point3)>
:   

*field* **vertexIndex, normalIndex, texcoordIndex** : std::vector&lt;int>
:   Three per triangle; −1 where absent

**triangleCount**() → size_t
:   

## **futaba::loadImage**(path) → [Image](#api-Image) <span class="src">parser/image_loader.h</span> { #api-loadImage .api data-toc-label="loadImage" }

Loads an image as packed texels. Throws on failure.

- **Parameter** `path` (std::string): PNG, JPG, BMP, TGA, HDR or EXR
- **Returns** → [Image](#api-Image)

## *struct* futaba::**Image** <span class="src">parser/image_loader.h</span> { #api-Image .api data-toc-label="Image" }

*field* **width, height** : int
:   

*field* **format** : [TexelFormat](textures.md#api-TexelFormat)
:   SRGB8 for 8-bit files, RGB9E5 for HDR and EXR

*field* **texels** : std::vector&lt;uint32_t>
:   One word per pixel, row 0 at the top
