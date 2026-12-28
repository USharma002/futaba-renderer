# Normal map

## Description

The `normalmap` wrapper replaces the shading normal with one read from a texture, so a flat surface is lit as if it had fine detail. The nested BSDF doesn't change: it only gets a different [frame](../math/frame.md).

## What the texture stores

Each texel holds a normal as a colour. A colour channel lies in \([0, 1]\) and a component of a normal in \([-1, 1]\), so the colour \(c\) is mapped back with

$$
d = 2c - 1
$$

The components of \(d\) are measured along the axes of the texture itself: \(x\) is the direction of \(u\), \(y\) the direction of \(v\), and \(z\) points straight out of the image. Most normals point almost straight out, close to \(d = (0, 0, 1)\). That is the colour \((0.5, 0.5, 1)\), which is why normal maps look light blue.

To use \(d\) on a triangle, the same three axes are needed in world space. The \(z\) axis is the surface normal \(n\). The other two are the tangent \(T\) and the bitangent \(B\).

## The triangle in texture space

Every vertex has a position \(p_i\) and texture coordinates \((u_i, v_i)\). The texture coordinates are a flat copy of the triangle, drawn on the texture:

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 720 325" aria-label="Left: a triangle on the normal map in texture space, with its first edge split into a step along u and a step along v. Right: the same triangle on the surface, with the same edge split into the same steps along T and B.">
  <defs>
    <g id="nm-bricks">
      <rect width="100" height="100" style="fill: #a3a3f4"/>
      <path d="M0 20 H100 M0 40 H100 M0 60 H100 M0 80 H100" style="stroke: #7fc4dc; stroke-width: 1.2"/>
      <path d="M40 0 V20 M80 0 V20 M20 20 V40 M60 20 V40 M40 40 V60 M80 40 V60 M20 60 V80 M60 60 V80 M40 80 V100 M80 80 V100" style="stroke: #d59be6; stroke-width: 1.2"/>
    </g>
    <marker id="nm-u" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,0 L10,5 L0,10 Z" style="fill: #d0342c"/></marker>
    <marker id="nm-v" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,0 L10,5 L0,10 Z" style="fill: #1f8a45"/></marker>
    <marker id="nm-e" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="5" markerHeight="5" orient="auto"><path d="M0,0 L10,5 L0,10 Z" style="fill: #ffe14a"/></marker>
    <marker id="nm-k" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,0 L10,5 L0,10 Z" style="fill: #1d1d1f"/></marker>
  </defs>
  <use href="#nm-bricks" transform="matrix(2.4 0 0 -2.4 40 270)"/>
  <use href="#nm-bricks" transform="matrix(2.16 0.51 0.79 -1.39 400 215)"/>
  <g style="fill: none; stroke: #1d1d1f; stroke-width: 2; stroke-linejoin: round">
    <path d="M220 150 L136 66"/>
    <path d="M601.5 183.8 L553.6 117.3"/>
    <path d="M100 210 L135 70" marker-end="url(#nm-k)"/>
    <path d="M473.8 193 L550.5 120.3" marker-end="url(#nm-k)"/>
  </g>
  <g style="fill: none; stroke: #d0342c; stroke-width: 2.5">
    <path d="M40 270 H304" marker-end="url(#nm-u)"/>
    <path d="M400 215 L616 266" marker-end="url(#nm-u)"/>
    <path d="M100 210 H220" marker-end="url(#nm-u)"/>
    <path d="M473.8 193 L581.8 218.5" marker-end="url(#nm-u)"/>
  </g>
  <g style="fill: none; stroke: #1f8a45; stroke-width: 2.5">
    <path d="M40 270 V8" marker-end="url(#nm-v)"/>
    <path d="M400 215 L479 76" marker-end="url(#nm-v)"/>
    <path d="M220 210 V152" marker-end="url(#nm-v)"/>
    <path d="M581.8 218.5 L601 185" marker-end="url(#nm-v)"/>
  </g>
  <g style="fill: none; stroke: #ffe14a; stroke-width: 3.5">
    <path d="M100 210 L218 151" marker-end="url(#nm-e)"/>
    <path d="M473.8 193 L599.5 184" marker-end="url(#nm-e)"/>
  </g>
  <path class="acc" d="M400 215 V143" marker-end="url(#dg-arrow-acc)"/>
  <g style="fill: #1d1d1f">
    <circle cx="100" cy="210" r="3.5"/><circle cx="220" cy="150" r="3.5"/><circle cx="136" cy="66" r="3.5"/>
    <circle cx="473.8" cy="193" r="3.5"/><circle cx="601.5" cy="183.8" r="3.5"/><circle cx="553.6" cy="117.3" r="3.5"/>
  </g>
  <text x="312" y="275" class="m">x = u</text>
  <text x="50" y="16" class="m">y = v</text>
  <text x="508" y="272" text-anchor="middle" class="m">T = ∂p/∂u</text>
  <text x="470" y="70" text-anchor="end" class="m">B = ∂p/∂v</text>
  <text x="400" y="134" text-anchor="middle" class="m">n</text>
  <g>
    <text x="92" y="207" text-anchor="end" class="m" style="fill: #1d1d1f">p₀</text>
    <text x="228" y="149" class="m" style="fill: #1d1d1f">p₁</text>
    <text x="136" y="56" text-anchor="middle" class="m" style="fill: #1d1d1f">p₂</text>
    <text x="152" y="172" text-anchor="middle" class="m" style="fill: #1d1d1f">E₁</text>
    <text x="110" y="138" text-anchor="end" class="m" style="fill: #1d1d1f">E₂</text>
    <text x="160" y="229" text-anchor="middle" class="m" style="fill: #1d1d1f">ΔU₁</text>
    <text x="227" y="187" class="m" style="fill: #1d1d1f">ΔV₁</text>
    <text x="466" y="196" text-anchor="end" class="m" style="fill: #1d1d1f">p₀</text>
    <text x="609" y="184" class="m" style="fill: #1d1d1f">p₁</text>
    <text x="553" y="108" text-anchor="middle" class="m" style="fill: #1d1d1f">p₂</text>
    <text x="538" y="180" text-anchor="middle" class="m" style="fill: #1d1d1f">E₁</text>
    <text x="506" y="152" text-anchor="end" class="m" style="fill: #1d1d1f">E₂</text>
    <text x="518" y="223" text-anchor="middle" class="m" style="fill: #1d1d1f">ΔU₁ T</text>
    <text x="600" y="209" class="m" style="fill: #1d1d1f">ΔV₁ B</text>
  </g>
  <text x="160" y="312" text-anchor="middle" class="label">Texture space</text>
  <text x="548" y="312" text-anchor="middle" class="label">World space</text>
</svg>
<figcaption>The same edge \(E_1\) in both spaces: \(\Delta U_1\) along the first axis, then \(\Delta V_1\) along the second.</figcaption>
</figure>

On the left, the \(x\) axis is \(u\) and the \(y\) axis is \(v\), so a point's coordinates in this frame are its texture coordinates: \((x, y) = (u, v)\). On the right, the same two numbers say how far to go along \(T\) and \(B\):

$$
p(u, v) = p_0 + (u - u_0)\, T + (v - v_0)\, B
$$

A step in \(x\) is a step in \(u\), and a step in \(y\) is a step in \(v\). The derivatives are therefore the same, and they are the two axes:

$$
\frac{\partial p}{\partial x} = \frac{\partial p}{\partial u} = T
\qquad
\frac{\partial p}{\partial y} = \frac{\partial p}{\partial v} = B
$$

## Solving for T and B

Each edge of the triangle is known in both spaces:

$$
\begin{aligned}
E_1 &= p_1 - p_0 & \Delta U_1 &= u_1 - u_0 & \Delta V_1 &= v_1 - v_0 \\
E_2 &= p_2 - p_0 & \Delta U_2 &= u_2 - u_0 & \Delta V_2 &= v_2 - v_0
\end{aligned}
$$

Putting \(p_1\) and \(p_2\) into \(p(u, v)\) gives one equation per edge:

$$
\begin{aligned}
E_1 &= \Delta U_1\, T + \Delta V_1\, B \\
E_2 &= \Delta U_2\, T + \Delta V_2\, B
\end{aligned}
$$

Only \(T\) and \(B\) are unknown, so two equations are enough. As matrices, with one vector per row:

$$
\begin{bmatrix} E_1 \\ E_2 \end{bmatrix}
=
\begin{bmatrix} \Delta U_1 & \Delta V_1 \\ \Delta U_2 & \Delta V_2 \end{bmatrix}
\begin{bmatrix} T \\ B \end{bmatrix}
$$

Multiplying both sides by the inverse of the \(2 \times 2\) matrix leaves \(T\) and \(B\) alone:

$$
\begin{bmatrix} T \\ B \end{bmatrix}
=
\frac{1}{\Delta U_1 \Delta V_2 - \Delta U_2 \Delta V_1}
\begin{bmatrix} \Delta V_2 & -\Delta V_1 \\ -\Delta U_2 & \Delta U_1 \end{bmatrix}
\begin{bmatrix} E_1 \\ E_2 \end{bmatrix}
$$

Written out, this is what `Triangle::uvDerivatives` computes:

$$
T = \frac{\Delta V_2\, E_1 - \Delta V_1\, E_2}{\Delta U_1 \Delta V_2 - \Delta U_2 \Delta V_1}
\qquad
B = \frac{\Delta U_1\, E_2 - \Delta U_2\, E_1}{\Delta U_1 \Delta V_2 - \Delta U_2 \Delta V_1}
$$

The denominator is twice the signed area of the triangle in texture space. If it is zero, the triangle has no area on the texture and the axes don't exist.

## Making the axes perpendicular

\(T\) lies in the plane of the triangle, but \(n\) is interpolated from the vertices, so the two are not exactly at 90°. The Gram–Schmidt process removes the part of \(T\) along \(n\):

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 520 195" aria-label="T leans towards n. Subtracting its part along n leaves a vector perpendicular to n.">
  <path class="acc" d="M170 165 V35" marker-end="url(#dg-arrow-acc)"/>
  <path class="warn" d="M170 165 L330 107" style="stroke-width: 1.3" marker-end="url(#dg-arrow-warn)"/>
  <path class="ln dash" d="M170 107 H326"/>
  <path class="ln dash" d="M330 111 V160"/>
  <path class="warn" d="M170 165 H330" marker-end="url(#dg-arrow-warn)"/>
  <circle cx="170" cy="107" r="3"/>
  <text x="170" y="25" text-anchor="middle" class="m">n</text>
  <text x="340" y="106" class="m">T</text>
  <text x="160" y="142" text-anchor="end" class="m">(n · T) n</text>
  <text x="340" y="170" class="m">T − (n · T) n</text>
</svg>
<figcaption>Subtracting \((n \cdot T)\, n\) from \(T\) leaves the part perpendicular to \(n\).</figcaption>
</figure>

$$
s = \operatorname{normalize}\bigl( T - (n \cdot T)\, n \bigr)
\qquad
t = n \times s
$$

\(s\) and \(t\) are the unit versions of \(T\) and \(B\). The lengths are dropped because they only say how large the texture is on the surface, and the normal map needs directions.

## The new normal

With all three axes in world space, the normal from the texture is

$$
n' = \operatorname{normalize}(d_x\, s + d_y\, t + d_z\, n)
$$

It is normalized because stored and filtered colours rarely give an exact unit vector. The BSDF then gets a new frame around \(n'\), built from \(T\) in the same way:

$$
s' = \operatorname{normalize}\bigl( T - (n' \cdot T)\, n' \bigr)
\qquad
t' = n' \times s'
$$

## Limits

- Only the shading changes. The geometry stays flat, so silhouettes and shadows do too.
- The mesh needs texture coordinates.
- \(t\) comes from \(n \times s\), not from \(B\). Where the texture is mirrored on the mesh, \(t\) points against \(v\); where it is skewed, \(t\) is only close to \(B\).
- If a material also has a [bump map](bumpmap.md), the bump map replaces the normal map.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `normalmap` | texture | — | \(c\): the normals as colours, read raw |

## Files

- `src/bsdfs/normal_map.cuh`
- `src/shapes/triangle.cuh` (`Triangle::uvDerivatives`: \(T\) and \(B\))
- `src/frame/frame.cuh` (`Frame`: Gram–Schmidt)
- `src/scene/scene.cuh` (`Scene::bsdf`)

## API

[`normalMapFrame`](../api/bsdf.md#api-normalMapFrame), [`Frame`](../api/math.md#api-Frame), [`Material`](../api/bsdf.md#api-Material).

All entries: [BSDFs API](../api/bsdf.md).

## References

- thebennybox, [Normal Mapping Mathematics](https://www.youtube.com/watch?v=4FaWLgsctqY)
- Joey de Vries, [LearnOpenGL: Normal Mapping](https://learnopengl.com/Advanced-Lighting/Normal-Mapping)

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bumpmap_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bumpmap_ref.jpg"/>
</div>
<figcaption>Plastic eggs with no map, a bump map and a normal map. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
