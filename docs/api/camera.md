# Camera, film and tone mapping API

## *class* futaba::**PerspectiveCamera** <span class="src">sensors/perspective.cuh</span> { #api-PerspectiveCamera .api data-toc-label="PerspectiveCamera" }

Perspective camera with an optional thin lens. With apertureRadius > 0, rays start on the lens and converge on the plane at focusDistance.

*field* **position** : [Point3f](math.md#api-Point3)
:   

*field* **forward, right, trueUp** : [Vector3f](math.md#api-Vector3)
:   Orthonormal camera frame

*field* **tanHalfFovY** : float
:   Tangent of half the vertical field of view

*field* **aspectRatio** : float
:   Width / height

*field* **apertureRadius** : float
:   Lens radius; 0 is a pinhole

*field* **focusDistance** : float
:   Distance to the plane in focus

**PerspectiveCamera**(pos, target, up, fovY, aspect)
:   - **Parameter** `pos` ([Point3f](math.md#api-Point3))
    - **Parameter** `target` ([Point3f](math.md#api-Point3))
    - **Parameter** `up` ([Vector3f](math.md#api-Vector3))
    - **Parameter** `fovY` (float): Vertical field of view in degrees
    - **Parameter** `aspect` (float)

**sampleRay**(u, v, lensSample) → [Ray3f](math.md#api-Ray3f)
:   - **Parameter** `u, v` (float): Image position in [0, 1]<sup>2</sup>, (0, 0) at the top left
    - **Parameter** `lensSample` ([Point2f](math.md#api-Point3)): Uniform sample for the lens
    - **Returns** → [Ray3f](math.md#api-Ray3f): Primary ray

**setFov, setAperture, setFocusDistance, setPosition, setTarget, setUp**(value)
:   - **Parameter** `value`

## *class* futaba::**HDRFilm** <span class="src">films/hdrfilm.cuh</span> { #api-HDRFilm .api data-toc-label="HDRFilm" }

Per-pixel sum of radiance samples in device memory.

*field* **width, height** : int
:   

*field* **d_pixels** : [Color3f](math.md#api-Vector3)\*
:   Device buffer of sums

*field* **d_albedo, d_normal** : [Color3f](math.md#api-Vector3)\*
:   Denoiser guide sums

*field* **sampleCount** : int
:   Samples accumulated so far

**HDRFilm**(width, height)
:   - **Parameter** `width, height` (int)

**clear**()
:   Zero the buffer and the sample count.

**toBitmap**() → [Bitmap](#api-Bitmap)\*
:   - **Returns** → [Bitmap](#api-Bitmap)\*: Host copy of the mean (sum / sampleCount)

## *class* futaba::**Bitmap** <span class="src">films/bitmap.h</span> { #api-Bitmap .api data-toc-label="Bitmap" }

Linear RGB image on the host, row-major.

*field* **width, height** : int
:   

*field* **pixels** : std::vector&lt;[Color3f](math.md#api-Vector3)>
:   

**operator()**(x, y) → [Color3f](math.md#api-Vector3)&
:   - **Parameter** `x, y` (int)
    - **Returns** → [Color3f](math.md#api-Vector3)&: Pixel

**saveEXR**(filename) → bool
:   - **Parameter** `filename` (std::string): Appends .exr if missing
    - **Returns** → bool: True on success

## *enum* futaba::**TonemapType** <span class="src">render/tonemap.cuh</span> { #api-TonemapType .api data-toc-label="TonemapType" }

Display mapping applied before the sRGB curve.

- **Value** `None`: Clamp only
- **Value** `Reinhard`: c / (1 + c)
- **Value** `ACES`: ACES filmic fit
- **Value** `Filmic`: Uncharted 2 (Hable), exposure bias 2, white point 11.2

## **futaba::tonemap**(c, type) → [Color3f](math.md#api-Vector3) <span class="src">render/tonemap.cuh</span> { #api-tonemap .api data-toc-label="tonemap" }

- **Parameter** `c` ([Color3f](math.md#api-Vector3)): Linear radiance
- **Parameter** `type` ([TonemapType](#api-TonemapType))
- **Returns** → [Color3f](math.md#api-Vector3): Tone-mapped colour
