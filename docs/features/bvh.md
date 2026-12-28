# BVH

## Description

A bounding volume hierarchy is a tree of [boxes](../math/aabb.md). Each node's box encloses everything below it, and the leaves hold the triangles. When a ray misses a box, the whole subtree is skipped:

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 262" role="img" aria-label="Nested boxes around triangles and the matching tree. The ray misses box B, so everything inside it is skipped">
  <rect x="24.1" y="21.0" width="262.3" height="214.4" style="fill: var(--accent); fill-opacity: 0.05; stroke: var(--accent); stroke-width: 2"/>
  <rect x="30.1" y="27.0" width="98.9" height="202.4" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent); stroke-width: 2"/>
  <rect x="175.0" y="36.3" width="105.4" height="184.8" style="fill: none; stroke: var(--warn); stroke-width: 2"/>
  <rect x="36.1" y="33.0" width="65.9" height="55.0" style="fill: none; stroke: var(--warn); stroke-width: 2"/>
  <path d="M66.7,75.0 L39.1,85.0 L44.2,56.0 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <path d="M98.9,65.0 L71.3,55.0 L93.8,36.0 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <rect x="44.0" y="162.3" width="79.0" height="61.2" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent); stroke-width: 2"/>
  <path d="M76.0,187.8 L47.0,192.9 L57.0,165.3 Z" style="fill: var(--ink); fill-opacity: 0.85"/>
  <path d="M112.4,220.4 L91.6,199.6 L120.0,192.0 Z" style="fill: var(--ink); fill-opacity: 0.85"/>
  <rect x="181.0" y="42.3" width="89.0" height="59.5" style="fill: none; stroke: var(--dim); stroke-width: 1.3; stroke-dasharray: 4 4"/>
  <path d="M213.0,72.9 L184.0,67.8 L203.0,45.3 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <path d="M267.0,84.0 L241.5,98.7 L241.5,69.3 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <rect x="185.1" y="161.1" width="89.4" height="53.9" style="fill: none; stroke: var(--dim); stroke-width: 1.3; stroke-dasharray: 4 4"/>
  <path d="M212.2,193.4 L188.1,176.5 L214.8,164.1 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <path d="M271.4,204.4 L243.0,212.0 L250.6,183.6 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <text x="124.0" y="42.0" text-anchor="end" style="font-size: 13px; font-weight: 600">A</text>
  <text x="181.0" y="51.3" text-anchor="start" style="font-size: 13px; font-weight: 600">B</text>
  <path d="M18,248 L172,8" class="ln" style="stroke-width: 2" marker-end="url(#dg-arrow)"/>
  <path d="M470,61 L395,99" style="stroke: var(--ink); stroke-width: 1.4; fill: none"/>
  <path d="M470,61 L545,99" style="stroke: var(--ink); stroke-width: 1.4; fill: none"/>
  <path d="M395,131 L358,169" style="stroke: var(--ink); stroke-width: 1.4; fill: none"/>
  <path d="M395,131 L432,169" style="stroke: var(--ink); stroke-width: 1.4; fill: none"/>
  <path d="M545,131 L508,169" style="stroke: var(--dim); stroke-width: 1.4; fill: none; stroke-dasharray: 4 4"/>
  <path d="M545,131 L582,169" style="stroke: var(--dim); stroke-width: 1.4; fill: none; stroke-dasharray: 4 4"/>
  <rect x="442.0" y="29" width="56" height="32" rx="4" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent); stroke-width: 2"/>
  <text x="470.0" y="50.0" text-anchor="middle" style="font-size: 13px; ">root</text>
  <rect x="373.0" y="99" width="44" height="32" rx="4" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent); stroke-width: 2"/>
  <text x="395.0" y="120.0" text-anchor="middle" style="font-size: 13px; ">A</text>
  <rect x="523.0" y="99" width="44" height="32" rx="4" style="fill: none; stroke: var(--warn); stroke-width: 2"/>
  <text x="545.0" y="120.0" text-anchor="middle" style="font-size: 13px; ">B</text>
  <rect x="330.0" y="169" width="56" height="32" rx="4" style="fill: none; stroke: var(--warn); stroke-width: 2"/>
  <text x="358.0" y="190.0" text-anchor="middle" style="font-size: 13px; "></text>
  <path d="M346.0,178.0 L353.8,191.5 L338.2,191.5 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <path d="M370.0,178.0 L377.8,191.5 L362.2,191.5 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <rect x="404.0" y="169" width="56" height="32" rx="4" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent); stroke-width: 2"/>
  <text x="432.0" y="190.0" text-anchor="middle" style="font-size: 13px; "></text>
  <path d="M420.0,178.0 L427.8,191.5 L412.2,191.5 Z" style="fill: var(--ink); fill-opacity: 0.85"/>
  <path d="M444.0,178.0 L451.8,191.5 L436.2,191.5 Z" style="fill: var(--ink); fill-opacity: 0.85"/>
  <rect x="480.0" y="169" width="56" height="32" rx="4" style="fill: none; stroke: var(--dim); stroke-width: 1.3; stroke-dasharray: 4 4"/>
  <text x="508.0" y="190.0" text-anchor="middle" style="font-size: 13px; "></text>
  <path d="M496.0,178.0 L503.8,191.5 L488.2,191.5 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <path d="M520.0,178.0 L527.8,191.5 L512.2,191.5 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <rect x="554.0" y="169" width="56" height="32" rx="4" style="fill: none; stroke: var(--dim); stroke-width: 1.3; stroke-dasharray: 4 4"/>
  <text x="582.0" y="190.0" text-anchor="middle" style="font-size: 13px; "></text>
  <path d="M570.0,178.0 L577.8,191.5 L562.2,191.5 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <path d="M594.0,178.0 L601.8,191.5 L586.2,191.5 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <rect x="320.0" y="232.0" width="16.0" height="14.0" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent); stroke-width: 2"/>
  <text x="342.0" y="244.0" text-anchor="start" style="font-size: 13px; ">box hit</text>
  <rect x="413.0" y="232.0" width="16.0" height="14.0" style="fill: none; stroke: var(--warn); stroke-width: 2"/>
  <text x="435.0" y="244.0" text-anchor="start" style="font-size: 13px; ">box missed</text>
  <rect x="524.0" y="232.0" width="16.0" height="14.0" style="fill: none; stroke: var(--dim); stroke-width: 1.3; stroke-dasharray: 4 4"/>
  <text x="546.0" y="244.0" text-anchor="start" style="font-size: 13px; ">never tested</text>
</svg>
<figcaption>The ray misses box B, so nothing inside B is tested. Only two of the eight triangles are.</figcaption>
</figure>

Rendering uses the OptiX hardware BVH. This one is built on the CPU and is used by the [heatmap](../integrators/debug.md) integrator, which counts the nodes a ray visits.

## Build

`BVH::build` starts with one node holding all the triangles and splits it recursively. A good split gives small boxes, since the chance that a ray hits a box grows with its surface area. The surface area heuristic (SAH) scores a split by

$$
C = N_L A_L + N_R A_R
$$

where \(N\) is the number of triangles on each side and \(A\) the surface area of their box. On each axis the centroids are sorted into 12 bins, and only the 11 planes between bins are tried:

<figure class="diagram">
<svg class="dg" viewBox="0 0 620 275" role="img" aria-label="Triangles sorted into twelve bins by centroid, with the cost of each split plane below. The cheapest plane falls in the gap between two clusters">
  <path d="M60.0,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M100.4,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M140.8,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M181.2,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M221.7,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M262.1,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M302.5,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M342.9,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M383.3,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M423.8,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M464.2,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M504.6,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <path d="M545.0,30 V150" style="stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.6; stroke-dasharray: 3 4"/>
  <rect x="43.1" y="45.1" width="165.9" height="89.2" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent); stroke-width: 2"/>
  <rect x="431.9" y="46.3" width="132.5" height="88.5" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent); stroke-width: 2"/>
  <path d="M79.7,73.5 L47.1,85.3 L53.2,51.2 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <circle cx="60.0" cy="70.0" r="3.2" fill="var(--ink)"/>
  <path d="M107.9,130.3 L75.3,118.5 L101.8,96.2 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <circle cx="95.0" cy="115.0" r="3.2" fill="var(--ink)"/>
  <path d="M128.5,81.7 L106.2,55.2 L140.3,49.1 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <circle cx="125.0" cy="62.0" r="3.2" fill="var(--ink)"/>
  <path d="M178.1,116.5 L143.6,119.5 L158.3,88.1 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <circle cx="160.0" cy="108.0" r="3.2" fill="var(--ink)"/>
  <path d="M205.0,92.3 L175.0,75.0 L205.0,57.7 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <circle cx="195.0" cy="75.0" r="3.2" fill="var(--ink)"/>
  <path d="M469.3,83.2 L435.9,92.1 L444.8,58.7 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <circle cx="450.0" cy="78.0" r="3.2" fill="var(--ink)"/>
  <path d="M506.8,130.8 L480.3,108.5 L512.9,96.7 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <circle cx="500.0" cy="112.0" r="3.2" fill="var(--ink)"/>
  <path d="M560.3,82.9 L526.2,76.8 L548.5,50.3 Z" style="fill: var(--ink); fill-opacity: 0.3"/>
  <circle cx="545.0" cy="70.0" r="3.2" fill="var(--ink)"/>
  <path d="M221.7,22 V158" style="stroke: var(--warn); stroke-width: 2.4"/>
  <text x="221.7" y="15.0" text-anchor="middle" style="font-size: 13px; ">split</text>
  <rect x="91.4" y="203.3" width="18.0" height="58.7" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="131.8" y="211.4" width="18.0" height="50.6" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="172.2" y="216.4" width="18.0" height="45.6" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="212.7" y="231.6" width="18.0" height="30.4" style="fill: var(--warn); fill-opacity: 0.9"/>
  <rect x="253.1" y="231.6" width="18.0" height="30.4" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="293.5" y="231.6" width="18.0" height="30.4" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="333.9" y="231.6" width="18.0" height="30.4" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="374.3" y="231.6" width="18.0" height="30.4" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="414.8" y="231.6" width="18.0" height="30.4" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="455.2" y="205.8" width="18.0" height="56.2" style="fill: var(--dim); fill-opacity: 0.45"/>
  <rect x="495.6" y="196.5" width="18.0" height="65.5" style="fill: var(--dim); fill-opacity: 0.45"/>
  <path d="M60.0,262 H545.0" class="ln" style="stroke-width: 1.2"/>
  <path d="M60.0,182.0 H545.0" style="stroke: var(--accent); stroke-width: 1.6; stroke-dasharray: 5 4"/>
  <text x="553.0" y="186.0" text-anchor="start" style="font-size: 13px; ">leaf</text>
  <text x="52.0" y="226.0" text-anchor="end" style="font-size: 13px; ">cost</text>
</svg>
<figcaption>One axis in 2D, with perimeter as the area. Bars show the cost of each plane, and the dashed line that of not splitting.</figcaption>
</figure>

The cheapest plane over the three axes wins. A node stays a leaf if it has at most two triangles, or if no split is cheaper than \(N A\), the cost of the node itself.

## Traversal

`intersectBVH` keeps a stack of nodes to visit, starting with the root:

1. Pop a node, and skip it if the ray misses its box or enters it beyond the closest hit so far.
2. At a leaf, test the triangles and keep the closest hit.
3. Otherwise push both children.

## Two levels

Each mesh has its own BVH in object space, the BLAS. A second one over the instances' world boxes, the TLAS, leads to the meshes, and the ray is moved into object space to enter a BLAS. A mesh used many times is therefore stored once, as in the [OptiX structure](gpu-scene.md).

## Files

- `src/accel/bvh.cuh`
- `src/scene/scene_upload.cpp`
- `src/render/scene_trace.cuh`

## API

[`BVH`](../api/gpu-scene.md#api-BVH), [`AABB`](../api/math.md#api-AABB), [`Scene`](../api/gpu-scene.md#api-Scene).

All entries: [GPU scene and ray tracing API](../api/gpu-scene.md).
