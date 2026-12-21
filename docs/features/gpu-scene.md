# GPU scene and ray tracing

## Description

`Scene` holds device pointers to the vertices, faces, meshes, instances, materials, emitters and textures, and is passed to kernels by value. A `Mesh` is a range of the shared vertex and face arrays, stored once however many instances use it. Ray queries go to OptiX through a two-level structure: one acceleration structure per mesh in object space, and one over the `MeshInstance`s with their `to_world` matrices. A hit is built in object space and moved to world space, normals with the inverse transpose, so mirrored and non-uniformly scaled instances shade correctly.

Secondary rays are offset along the geometric normal by an amount that grows with the position, so the offset stays above float precision at large coordinates.

<figure class="diagram">
<svg aria-label="One mesh placed three times, and a ray moved into object space" class="dg" role="img" viewBox="0 0 640 326">
<text class="label" text-anchor="middle" x="120" y="22">Object space (GAS)</text>
<rect fill="var(--side)" height="235" rx="4" stroke="var(--dim)" width="220" x="10" y="30"></rect>
<g class="ln" marker-end="url(#dg-arrow)"><line x1="120" x2="195" y1="150" y2="150"></line><line x1="120" x2="120" y1="150" y2="75"></line></g>
<text class="muted" x="200" y="154">x</text><text class="muted" x="116" y="70">y</text>
<use href="#dg-mesh" transform="translate(120,150) scale(1.4)"></use>
<text class="muted" x="20" y="48">built once</text>
<line class="warn" marker-end="url(#dg-arrow-warn)" x1="145" x2="128" y1="231" y2="173"></line>
<circle cx="127" cy="171" fill="var(--warn)" r="3"></circle>
<text class="label" text-anchor="middle" x="460" y="22">World space (IAS)</text>
<rect fill="var(--side)" height="235" rx="4" stroke="var(--dim)" width="340" x="290" y="30"></rect>
<use href="#dg-mesh" transform="translate(360,90) rotate(15) scale(0.9)"></use>
<use href="#dg-mesh" transform="translate(560,115) rotate(-35) scale(1.3)"></use>
<use href="#dg-mesh" transform="translate(450,205) rotate(-20) scale(0.8)"></use>
<line class="warn" marker-end="url(#dg-arrow-warn)" x1="488" x2="459" y1="255" y2="216"></line>
<circle cx="458" cy="215" fill="var(--warn)" r="3"></circle>
<g class="acc dash" marker-end="url(#dg-arrow-acc)">
<path d="M232,108 Q285,70 322,82"></path>
<path d="M232,160 Q380,180 515,125"></path>
<path d="M232,200 Q330,250 418,212"></path>
</g>
<g>
<text style="font-size: 13px; fill: var(--accent)" x="232" y="70">toWorld<tspan baseline-shift="sub" style="font-size: 9px">0</tspan></text>
<text style="font-size: 13px; fill: var(--accent)" x="338" y="190">toWorld<tspan baseline-shift="sub" style="font-size: 9px">1</tspan></text>
<text style="font-size: 13px; fill: var(--accent)" x="296" y="246">toWorld<tspan baseline-shift="sub" style="font-size: 9px">2</tspan></text>
</g>
<path class="warn dash" d="M484,264 Q320,330 152,238" marker-end="url(#dg-arrow-warn)"></path>
<text style="font-size: 13px; fill: var(--warn)" text-anchor="middle" x="320" y="318">toWorld<tspan baseline-shift="sub" style="font-size: 9px">2</tspan><tspan baseline-shift="super" style="font-size: 9px">−1</tspan></text>
</svg>
<figcaption>OptiX builds one geometry acceleration structure (GAS) in object space. The instance acceleration structure (IAS) places that mesh three times using the blue transforms. For instance 2, the inverse transform <code>toObject</code> maps the red ray into object space for intersection with the shared GAS.</figcaption>
</figure>

## Files

- `src/scene/scene.cuh`
- `src/shapes/triangle.cuh`
- `src/shapes/mesh.cuh`
- `src/shapes/instance.cuh`
- `src/integrator/surface_interaction.cuh`
- `src/accel/optix_accel.*`
- `src/accel/optix_context.h`
- `src/render/scene_trace.cuh`
- `src/render/optix_programs.cu`
- `src/accel/bvh.cuh`

## API

[`Scene`](../api/gpu-scene.md#api-Scene), [`SurfaceInteraction`](../api/gpu-scene.md#api-SurfaceInteraction), [`Triangle`](../api/gpu-scene.md#api-Triangle), [`Mesh`](../api/gpu-scene.md#api-Mesh), [`MeshInstance`](../api/gpu-scene.md#api-MeshInstance), [`OptixAccel`](../api/gpu-scene.md#api-OptixAccel), [`optixContext`](../api/gpu-scene.md#api-optixContext), [`BVH`](../api/gpu-scene.md#api-BVH). All entries: [GPU scene and ray tracing API](../api/gpu-scene.md).

!!! note

    The software two-level `BVH` in `bvh.cuh` mirrors the OptiX structure and is used only by the [heatmap](../integrators/debug.md) integrator, which counts the nodes it visits.

## Renders

**Instancing.** 100 teapots, all instances of the same two meshes, with random rotation, scale and material: the triangles are stored once and rendered 100 times.

<figure>
<img alt="100 instanced teapots rendered by Futaba" src="../images/instancing.jpg"/>
<figcaption>100 teapots: 201 instances (a body and a lid per teapot, and the floor) of three stored meshes.</figcaption>
</figure>
