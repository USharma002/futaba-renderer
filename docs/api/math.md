# Core math API

## *struct* futaba::**Vector3** <span class="src">core/types.cuh</span> { #api-Vector3 .api data-toc-label="Vector3" }

Three-component vector, templated on the scalar type. `Vector3f`, `Vector3i`, `Color3f` (linear RGB) and `Normal3f` are all `Vector3<float>` or `Vector3<int>`. `Vector2` is the two-component equivalent.

*field* **x, y, z** : T
:   Components

**Vector3**(x, y, z)
:   Construct from components; one value fills all three.

    - **Parameter** `x, y, z` (T): Components

**operator[]**(i) → T
:   - **Parameter** `i` (int): 0 = x, 1 = y, 2 = z
    - **Returns** → T: The component

**operator+, -, \*, /**(v) → [Vector3](#api-Vector3)
:   Component-wise arithmetic, also as `+=`, `*=`.

    - **Parameter** `v` ([Vector3](#api-Vector3) or T): Component-wise operand or scalar

**length**() → T
:   - **Returns** → T: Euclidean length

**lengthSquared**() → T
:   - **Returns** → T: Squared length

## *struct* futaba::**Point3** <span class="src">core/types.cuh</span> { #api-Point3 .api data-toc-label="Point3" }

Three-component point, a separate type from `Vector3` so that meaningless operations do not compile: point − point is a vector, point + vector is a point. Point + point and point × scalar exist only for affine combinations such as barycentric interpolation. `Point2` is the two-component equivalent.

*field* **x, y, z** : T
:   Coordinates

**operator-**(p) → [Vector3](#api-Vector3)
:   - **Parameter** `p` ([Point3](#api-Point3)): Another point
    - **Returns** → [Vector3](#api-Vector3): The vector from p to this point

**operator+**(v) → [Point3](#api-Point3)
:   - **Parameter** `v` ([Vector3](#api-Vector3)): Offset
    - **Returns** → [Point3](#api-Point3): The moved point

## **futaba::dot**(a, b) → T <span class="src">core/types.cuh</span> { #api-dot .api data-toc-label="dot" }

- **Parameter** `a, b` ([Vector3](#api-Vector3))
- **Returns** → T: Dot product

## **futaba::cross**(a, b) → [Vector3](#api-Vector3) <span class="src">core/types.cuh</span> { #api-cross .api data-toc-label="cross" }

- **Parameter** `a, b` ([Vector3](#api-Vector3))
- **Returns** → [Vector3](#api-Vector3): Cross product a × b

## **futaba::normalize**(v) → [Vector3f](#api-Vector3) <span class="src">core/types.cuh</span> { #api-normalize .api data-toc-label="normalize" }

- **Parameter** `v` ([Vector3f](#api-Vector3))
- **Returns** → [Vector3f](#api-Vector3): v scaled to unit length; v unchanged if its length is zero

## **futaba::clamp**(v, lo, hi) → float <span class="src">core/types.cuh</span> { #api-clamp .api data-toc-label="clamp" }

- **Parameter** `v, lo, hi` (float)
- **Returns** → float: v limited to [lo, hi]

## *struct* futaba::**Matrix4f** <span class="src">core/types.cuh</span> { #api-Matrix4f .api data-toc-label="Matrix4f" }

4×4 row-major matrix `m[row][column]` for affine and projective transforms. Column 3 holds the translation.

*field* **m** : float[4][4]
:   Elements

**Matrix4f**()
:   Identity matrix.

**operator\***(rhs) → [Matrix4f](#api-Matrix4f)
:   - **Parameter** `rhs` ([Matrix4f](#api-Matrix4f))
    - **Returns** → [Matrix4f](#api-Matrix4f): Matrix product

**operator\***(v) → [Vector3f](#api-Vector3)
:   - **Parameter** `v` ([Vector3f](#api-Vector3)): Direction
    - **Returns** → [Vector3f](#api-Vector3): Transformed direction, without translation

**operator\***(p) → [Point3f](#api-Point3)
:   - **Parameter** `p` ([Point3f](#api-Point3)): Point
    - **Returns** → [Point3f](#api-Point3): Transformed point, divided by w for projective matrices

*static* **translate**(v) → [Matrix4f](#api-Matrix4f)
:   - **Parameter** `v` ([Vector3f](#api-Vector3)): Offset

*static* **scale**(v) → [Matrix4f](#api-Matrix4f)
:   - **Parameter** `v` ([Vector3f](#api-Vector3)): Scale per axis

*static* **rotate**(axis, angle) → [Matrix4f](#api-Matrix4f)
:   - **Parameter** `axis` ([Vector3f](#api-Vector3)): Rotation axis
    - **Parameter** `angle` (float): Angle in degrees
    - **Returns** → [Matrix4f](#api-Matrix4f): Rotation by Rodrigues' formula

*static* **lookAt**(origin, target, up) → [Matrix4f](#api-Matrix4f)
:   - **Parameter** `origin` ([Point3f](#api-Point3)): Camera position
    - **Parameter** `target` ([Point3f](#api-Point3)): Point looked at
    - **Parameter** `up` ([Vector3f](#api-Vector3)): Up direction
    - **Returns** → [Matrix4f](#api-Matrix4f): Camera-to-world matrix; the camera looks down +z

**transpose**() → [Matrix4f](#api-Matrix4f)
:   

**inverse**() → [Matrix4f](#api-Matrix4f)
:   - **Returns** → [Matrix4f](#api-Matrix4f): Inverse of an affine matrix

**determinant**() → float
:   - **Returns** → float: Determinant of the upper 3×3 part

## **futaba::fresnel**(cosThetaI, extIOR, intIOR) → float <span class="src">core/common.cuh</span> { #api-fresnel .api data-toc-label="fresnel" }

- **Parameter** `cosThetaI` (float): Cosine between the normal and the incident direction; negative if incident from inside
- **Parameter** `extIOR` (float): Index of refraction on the side of the normal
- **Parameter** `intIOR` (float): Index of refraction of the interior
- **Returns** → float: Unpolarized Fresnel reflectance of a dielectric interface; 1 under total internal reflection

## **futaba::fresnelConductor**(cosThetaI, eta, k) → float or [Color3f](#api-Vector3) <span class="src">core/common.cuh</span> { #api-fresnelConductor .api data-toc-label="fresnelConductor" }

- **Parameter** `cosThetaI` (float): Cosine of the incident angle
- **Parameter** `eta` (float or [Color3f](#api-Vector3)): Real part of the relative index of refraction
- **Parameter** `k` (float or [Color3f](#api-Vector3)): Imaginary part (absorption)
- **Returns** → float or [Color3f](#api-Vector3): Unpolarized Fresnel reflectance of a conductor

## **futaba::fresnelDiffuseReflectance**(eta) → float <span class="src">core/common.cuh</span> { #api-fresnelDiffuseReflectance .api data-toc-label="fresnelDiffuseReflectance" }

- **Parameter** `eta` (float): Relative index of refraction
- **Returns** → float: Hemispherical average of fresnel(), by fitted polynomials

## **futaba::getLuminance**(c) → float <span class="src">core/common.cuh</span> { #api-getLuminance .api data-toc-label="getLuminance" }

- **Parameter** `c` ([Color3f](#api-Vector3)): Linear sRGB colour
- **Returns** → float: Relative luminance, Rec. 709 weights

## **futaba::toSRGB**(c) → [Color3f](#api-Vector3) or float <span class="src">core/common.cuh</span> { #api-toSRGB .api data-toc-label="toSRGB" }

- **Parameter** `c` ([Color3f](#api-Vector3) or float): Linear value
- **Returns** → [Color3f](#api-Vector3) or float: Value encoded with the sRGB curve

## **futaba::SafeSqrt, SafeASin, SafeACos**(x) → float <span class="src">core/common.cuh</span> { #api-SafeSqrt-SafeASin-SafeACos .api data-toc-label="SafeSqrt, SafeASin, SafeACos" }

- **Parameter** `x` (float): Argument, clamped to the function's domain so rounding error can't give NaN
- **Returns** → float: Square root, arcsine or arccosine; angles in radians

## **futaba::CosTheta, AbsCosTheta, Cos2Theta, Sin2Theta, SinTheta, Tan2Theta, CosPhi, SinPhi**(w) → float <span class="src">core/common.cuh</span> { #api-CosTheta-Cos2Theta-Tan2Theta-CosPhi-SinPhi .api data-toc-label="CosTheta, SinTheta, Tan2Theta, CosPhi, SinPhi" }

- **Parameter** `w` ([Vector3f](#api-Vector3)): Direction in the local frame
- **Returns** → float: Trigonometric functions of the direction's spherical angles

## **futaba::infinity**() → float <span class="src">core/common.cuh</span> { #api-infinity .api data-toc-label="infinity" }

- **Returns** → float: Positive infinity, usable on host and device

## *struct* futaba::**Ray3f** <span class="src">core/ray.cuh</span> { #api-Ray3f .api data-toc-label="Ray3f" }

Ray segment o + t d with t in [mint, maxt]. `Ray` is an alias.

*field* **o** : [Point3f](#api-Point3)
:   Origin

*field* **d** : [Vector3f](#api-Vector3)
:   Direction

*field* **dRcp** : [Vector3f](#api-Vector3)
:   Component-wise 1 / d, for box tests

*field* **mint** : float
:   Start of the segment, default Epsilon (1e-4)

*field* **maxt** : float
:   End of the segment, default infinity

**Ray3f**(o, d, mint, maxt)
:   Construct a ray and compute dRcp.

    - **Parameter** `o` ([Point3f](#api-Point3)): Origin
    - **Parameter** `d` ([Vector3f](#api-Vector3)): Direction
    - **Parameter** `mint, maxt` (float): Optional segment

**Ray3f**(ray, mint, maxt)
:   Same ray, different segment.

    - **Parameter** `ray` ([Ray3f](#api-Ray3f)): Ray to copy
    - **Parameter** `mint, maxt` (float): New segment

**operator()**(t) → [Point3f](#api-Point3)
:   - **Parameter** `t` (float): Ray parameter
    - **Returns** → [Point3f](#api-Point3): o + t d

**update**()
:   Recompute dRcp after changing d.

## *struct* futaba::**AABB** <span class="src">core/aabb.cuh</span> { #api-AABB .api data-toc-label="AABB" }

Axis-aligned bounding box; see [AABB](../math/aabb.md). An empty box has min = +∞ and max = −∞.

*field* **min, max** : [Point3f](#api-Point3)
:   Corners

**expand**(p)
:   Grow the box to contain p.

    - **Parameter** `p` ([Point3f](#api-Point3)): Point to include

**expand**(box)
:   Grow the box to contain another box.

**isEmpty**() → bool
:   True if nothing has been added

**centroid**() → [Point3f](#api-Point3)
:   Centre of the box

**surfaceArea**() → float
:   Total area of the six faces

**transformed**(M) → AABB
:   Box around the eight corners moved by M; empty stays empty

**intersect**(ray, tMin, tMax) → bool
:   - **Parameter** `ray` ([Ray3f](#api-Ray3f))
    - **Parameter** `tMin, tMax` (float): Segment to test
    - **Returns** → bool: True if the ray overlaps the box in [tMin, tMax] (slab test)

## *struct* futaba::**DirectionCone** <span class="src">core/direction_cone.cuh</span> { #api-DirectionCone .api data-toc-label="DirectionCone" }

All directions within an angle of an axis; see [Direction cone](../math/direction-cone.md). A default-constructed cone is empty.

*field* **w** : [Vector3f](#api-Vector3)
:   Unit axis

*field* **cosTheta** : float
:   Cosine of the half-angle; +∞ if the cone is empty, −1 for the entire sphere

**DirectionCone**(w, cosTheta)
:   - **Parameter** `w` ([Vector3f](#api-Vector3)): Axis, normalized by the constructor
    - **Parameter** `cosTheta` (float): Cosine of the half-angle

**isEmpty**() → bool
:   True if the cone holds no direction

*static* **Union**(a, b) → [DirectionCone](#api-DirectionCone)
:   - **Parameter** `a, b` ([DirectionCone](#api-DirectionCone)): Cones to enclose
    - **Returns** → [DirectionCone](#api-DirectionCone): A cone that contains both

## *struct* futaba::**Frame** <span class="src">frame/frame.cuh</span> { #api-Frame .api data-toc-label="Frame" }

Orthonormal frame (s, t, n); see [Frame](../math/frame.md). BSDFs work in the local frame of the shading normal, where n = +z.

*field* **s, t** : [Vector3f](#api-Vector3)
:   Tangent and bitangent

*field* **n** : [Vector3f](#api-Vector3)
:   Normal

**Frame**(normal)
:   Frame with arbitrary tangents around the normal.

    - **Parameter** `normal` ([Vector3f](#api-Vector3)): Unit normal

**Frame**(normal, tangent)
:   - **Parameter** `normal` ([Vector3f](#api-Vector3)): Unit normal
    - **Parameter** `tangent` ([Vector3f](#api-Vector3)): Preferred tangent, made orthogonal to the normal

**to_local**(v) → [Vector3f](#api-Vector3)
:   - **Parameter** `v` ([Vector3f](#api-Vector3)): World-space vector
    - **Returns** → [Vector3f](#api-Vector3): v in (s, t, n) coordinates

**to_world**(v) → [Vector3f](#api-Vector3)
:   - **Parameter** `v` ([Vector3f](#api-Vector3)): Local vector
    - **Returns** → [Vector3f](#api-Vector3): v in world space

*static* **reflect**(v) → [Vector3f](#api-Vector3)
:   - **Parameter** `v` ([Vector3f](#api-Vector3)): Local direction
    - **Returns** → [Vector3f](#api-Vector3): Mirror reflection about the normal

*static* **refract**(wo, eta, wi) → bool
:   - **Parameter** `wo` ([Vector3f](#api-Vector3)): Local direction
    - **Parameter** `eta` (float): IOR on wo's side over the IOR on the other side
    - **Parameter** `wi` ([Vector3f](#api-Vector3)&): Refracted direction (output)
    - **Returns** → bool: False under total internal reflection
