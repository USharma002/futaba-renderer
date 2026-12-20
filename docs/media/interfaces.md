# Medium interfaces

## Description

Each shape instance has a `MediumInterface`. Its `inside` and `outside` fields index `Scene::media`, with −1 for vacuum. When the two fields differ, the volume path tracer compares the next ray direction \(\omega\) with the outward geometric normal \(n\). It selects `inside` if \(\omega\cdot n < 0\) and `outside` otherwise.

A `null` boundary lets the ray pass straight through. At a dielectric boundary, reflection keeps the ray in its current medium and transmission takes it across the interface.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 252" aria-label="A ray refracts into a slab and out again. At the top surface a reflected ray would stay outside. The outward normals point in opposite directions.">
  <rect x="16" y="82" width="528" height="88" fill="#eef5fa"/>
  <path class="ln" d="M16 82 H544 M16 170 H544"/>
  <g class="ln" marker-end="url(#dg-arrow)">
    <path d="M70 16 L198 82"/>
    <path d="M198 82 V15"/>
    <path d="M270 170 V237"/>
  </g>
  <path class="ln dash" d="M198 82 L326 16" marker-end="url(#dg-arrow)"/>
  <g class="acc" marker-end="url(#dg-arrow-acc)">
    <path d="M198 82 L270 170"/>
    <path d="M270 170 L398 236"/>
  </g>
  <circle cx="198" cy="82" r="3"/>
  <circle cx="270" cy="170" r="3"/>
  <text class="m" x="209" y="24">n</text>
  <text class="m" x="250" y="234">n</text>
  <text x="337" y="22">Reflection stays outside</text>
  <text class="label" x="27" y="67">Outside</text>
  <text class="label" x="27" y="130">Inside</text>
  <text class="label" x="27" y="209">Outside</text>
  <text x="278" y="120">Enter</text>
  <text class="m" x="278" y="140">ω · n &lt; 0</text>
  <text x="414" y="209">Exit</text>
  <text class="m" x="414" y="229">ω · n &gt; 0</text>
</svg>
<figcaption>Follow the blue ray. It travels downward at both crossings, but the outward geometric normal reverses. At each hit, ω is the direction the ray takes next.</figcaption>
</figure>

To find the starting medium, `mediumAt()` traces a ray straight up from the camera. At the first transition it identifies the side the ray came **from**. A positive dot product means the camera is inside, otherwise it is outside. With no transition, the path starts in vacuum.

For a glass of liquid, model three interfaces. The glass–air, glass–liquid and liquid–air surfaces each need their own pair of media and consistently oriented normals.

## Parameters

| XML | Meaning |
|---|---|
| `<ref name="interior" id="..."/>` or `<medium name="interior">` in a shape | Medium inside the shape |
| `<ref name="exterior" id="..."/>` or `<medium name="exterior">` in a shape | Medium outside the shape |
| `<ref id="..."/>` or `<medium>` in the sensor | Parsed but unused; the camera's medium comes from the boundaries above it |

## Files

- `src/medium/medium.cuh`
- `src/parser/scene_parser.cpp` (`setShapeMedium`)

## API

[`MediumInterface`](../api/media.md#api-MediumInterface). All entries: [Participating media API](../api/media.md).
