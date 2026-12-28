# AABB

## Description

An `AABB` is an axis-aligned bounding box, stored as its two corners `min` and `max`. A new box is empty, with `min` at \(+\infty\) and `max` at \(-\infty\), so `expand` works from the first point on. BVH nodes use it to skip everything inside a box that the ray misses.

## Ray intersection

A box is where three slabs overlap, one per axis. The ray \(o + t\,d\) crosses the two planes of the slab on axis \(a\) at

$$
t_0 = \frac{\text{min}_a - o_a}{d_a}, \qquad t_1 = \frac{\text{max}_a - o_a}{d_a}
$$

swapped if \(t_0 > t_1\). The ray is inside the box while it is inside all slabs at once, so it hits if the latest entry comes no later than the earliest exit:

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 326" role="img" aria-label="A ray whose x and y slab intervals overlap hits the box; one whose intervals do not overlap misses it">
  <text x="150" y="14" text-anchor="middle" style="font-size: 13px; font-weight: 600">Hit</text>
  <rect x="110" y="26" width="90" height="205" style="fill: var(--warn); fill-opacity: 0.12"/>
  <rect x="10" y="80" width="285" height="70" style="fill: #3f9e63; fill-opacity: 0.12"/>
  <path d="M110,26 L110,231" style="stroke: var(--warn); stroke-width: 1.3"/>
  <path d="M200,26 L200,231" style="stroke: var(--warn); stroke-width: 1.3"/>
  <path d="M10,80 L295,80" style="stroke: #3f9e63; stroke-width: 1.3"/>
  <path d="M10,150 L295,150" style="stroke: #3f9e63; stroke-width: 1.3"/>
  <rect x="110" y="80" width="90" height="70" style="fill: var(--accent); fill-opacity: 0.25; stroke: var(--ink); stroke-width: 2"/>
  <path d="M25,205 L270,82.5" class="ln" style="stroke-width: 2" marker-end="url(#dg-arrow)"/>
  <circle cx="25" cy="205" r="3.5" fill="var(--ink)"/>
  <circle cx="135" cy="150" r="4.5" style="fill: #3f9e63; stroke: var(--ink); stroke-width: 1.2"/>
  <text x="143" y="170" text-anchor="start" style="font-size: 13px; ">latest entry</text>
  <circle cx="200" cy="117.5" r="4.5" style="fill: var(--warn); stroke: var(--ink); stroke-width: 1.2"/>
  <text x="210" y="133.5" text-anchor="start" style="font-size: 13px; ">earliest exit</text>
  <rect x="123.2" y="258" width="64.8" height="12" rx="2" style="fill: var(--warn); fill-opacity: 0.75"/>
  <text x="54" y="269" text-anchor="end" style="font-size: 13px; ">x slab</text>
  <rect x="141.2" y="280" width="100.8" height="12" rx="2" style="fill: #3f9e63; fill-opacity: 0.75"/>
  <text x="54" y="291" text-anchor="end" style="font-size: 13px; ">y slab</text>
  <rect x="141.2" y="250" width="46.8" height="50" style="fill: var(--accent); fill-opacity: 0.3; stroke: var(--ink); stroke-width: 1.3"/>
  <text x="164.6" y="317" text-anchor="middle" style="font-size: 13px; ">overlap</text>
  <path d="M62.0,304 H288" class="ln" marker-end="url(#dg-arrow)" style="stroke-width: 1.2"/>
  <text class="m" x="296" y="309" text-anchor="start">t</text>
  <text x="480" y="14" text-anchor="middle" style="font-size: 13px; font-weight: 600">Miss</text>
  <rect x="440" y="26" width="90" height="205" style="fill: var(--warn); fill-opacity: 0.12"/>
  <rect x="340" y="80" width="285" height="70" style="fill: #3f9e63; fill-opacity: 0.12"/>
  <path d="M440,26 L440,231" style="stroke: var(--warn); stroke-width: 1.3"/>
  <path d="M530,26 L530,231" style="stroke: var(--warn); stroke-width: 1.3"/>
  <path d="M340,80 L625,80" style="stroke: #3f9e63; stroke-width: 1.3"/>
  <path d="M340,150 L625,150" style="stroke: #3f9e63; stroke-width: 1.3"/>
  <rect x="440" y="80" width="90" height="70" style="fill: var(--accent); fill-opacity: 0.25; stroke: var(--ink); stroke-width: 2"/>
  <path d="M410,225 L610,125" class="ln" style="stroke-width: 2" marker-end="url(#dg-arrow)"/>
  <circle cx="410" cy="225" r="3.5" fill="var(--ink)"/>
  <circle cx="560" cy="150" r="4.5" style="fill: #3f9e63; stroke: var(--ink); stroke-width: 1.2"/>
  <text x="590" y="108" text-anchor="middle" style="font-size: 13px; ">latest entry</text>
  <circle cx="530" cy="165" r="4.5" style="fill: var(--warn); stroke: var(--ink); stroke-width: 1.2"/>
  <text x="542" y="183" text-anchor="start" style="font-size: 13px; ">earliest exit</text>
  <rect x="413.6" y="258" width="64.8" height="12" rx="2" style="fill: var(--warn); fill-opacity: 0.75"/>
  <text x="384" y="269" text-anchor="end" style="font-size: 13px; ">x slab</text>
  <rect x="500.0" y="280" width="100.8" height="12" rx="2" style="fill: #3f9e63; fill-opacity: 0.75"/>
  <text x="384" y="291" text-anchor="end" style="font-size: 13px; ">y slab</text>
  <text x="489.2" y="317" text-anchor="middle" style="font-size: 13px; ">no overlap</text>
  <path d="M392.0,304 H618" class="ln" marker-end="url(#dg-arrow)" style="stroke-width: 1.2"/>
  <text class="m" x="626" y="309" text-anchor="start">t</text>
</svg>
<figcaption>The slab test in 2D. The bars show when the ray is inside each slab.</figcaption>
</figure>

`Ray` stores \(1/d\), so each box costs only multiplications. A ray parallel to a slab gives infinite distances, which the comparisons handle without a special case.

## Transform

`transformed(M)` moves the eight corners and returns the box around them. The result contains the moved box but is usually larger:

<figure class="diagram">
<svg class="dg" viewBox="0 0 600 215" role="img" aria-label="A box rotated by M, and the larger axis-aligned box around its moved corners">
  <rect x="65.0" y="73.0" width="130.0" height="64.0" style="fill: var(--accent); fill-opacity: 0.2; stroke: var(--accent); stroke-width: 2"/>
  <rect x="382.6" y="47.7" width="144.9" height="114.5" style="fill: var(--warn); fill-opacity: 0.08; stroke: var(--warn); stroke-width: 2"/>
  <path d="M382.6,104.7 L499.4,47.7 L527.4,105.3 L410.6,162.3 Z" style="fill: var(--accent); fill-opacity: 0.2; stroke: var(--accent); stroke-width: 2"/>
  <circle cx="382.6" cy="104.7" r="4" fill="var(--ink)"/>
  <circle cx="499.4" cy="47.7" r="4" fill="var(--ink)"/>
  <circle cx="527.4" cy="105.3" r="4" fill="var(--ink)"/>
  <circle cx="410.6" cy="162.3" r="4" fill="var(--ink)"/>
  <circle cx="65.0" cy="73.0" r="4" fill="var(--ink)"/>
  <circle cx="65.0" cy="137.0" r="4" fill="var(--ink)"/>
  <circle cx="195.0" cy="73.0" r="4" fill="var(--ink)"/>
  <circle cx="195.0" cy="137.0" r="4" fill="var(--ink)"/>
  <path d="M240,105 H325" class="ln" marker-end="url(#dg-arrow)"/>
  <text class="m" x="282" y="95" text-anchor="middle" style="font-size: 18px">M</text>
  <text x="130" y="205" text-anchor="middle" style="font-size: 13px; ">box</text>
  <text x="455" y="205" text-anchor="middle" style="font-size: 13px; ">moved corners and their new box</text>
</svg>
<figcaption>The new box, in red, encloses the moved one.</figcaption>
</figure>

## Files

- `src/core/aabb.cuh`
- `src/core/ray.cuh`

## API

[`AABB`](../api/math.md#api-AABB), [`Ray3f`](../api/math.md#api-Ray3f).

All entries: [Core math API](../api/math.md).
