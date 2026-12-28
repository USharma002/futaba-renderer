# Random numbers

## Description

Every pixel starts a new `Sampler` in every frame. Its seed combines the frame and pixel index, so no state has to be stored between frames:

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 145" role="img" aria-label="Frame and pixel are mixed into a seed for a pcg32 stream, which supplies the random numbers of one sample">
  <rect x="10" y="30" width="110" height="34" rx="4" style="fill: var(--side); stroke: var(--dim)"/>
  <text x="65" y="52" text-anchor="middle" style="font-size: 13px; ">frame</text>
  <rect x="10" y="96" width="110" height="34" rx="4" style="fill: var(--side); stroke: var(--dim)"/>
  <text x="65" y="118" text-anchor="middle" style="font-size: 13px; ">pixel</text>
  <rect x="190" y="63" width="100" height="34" rx="4" style="fill: var(--side); stroke: var(--dim)"/>
  <g class="code"><text x="240" y="85" text-anchor="middle" style="font-size: 13px">mixBits</text></g>
  <rect x="350" y="63" width="90" height="34" rx="4" style="fill: var(--accent); fill-opacity: 0.16; stroke: var(--accent)"/>
  <g class="code"><text x="395" y="85" text-anchor="middle" style="font-size: 13px">pcg32</text></g>
  <path d="M120,47 L184,72" class="ln" marker-end="url(#dg-arrow)"/>
  <path d="M120,113 L184,88" class="ln" marker-end="url(#dg-arrow)"/>
  <path d="M290,80 H344" class="ln" marker-end="url(#dg-arrow)"/>
  <text x="317" y="72" text-anchor="middle" style="font-size: 13px; font-size: 12px">seed</text>
  <path d="M440,80 H478" class="ln" marker-end="url(#dg-arrow)"/>
  <rect x="484" y="66" width="30" height="28" style="fill: none; stroke: var(--dim)"/>
  <text x="499" y="84" text-anchor="middle" class="m" style="font-size: 15px">u<tspan style="font-size: 11px" dy="3">1</tspan></text>
  <rect x="514" y="66" width="30" height="28" style="fill: none; stroke: var(--dim)"/>
  <text x="529" y="84" text-anchor="middle" class="m" style="font-size: 15px">u<tspan style="font-size: 11px" dy="3">2</tspan></text>
  <rect x="544" y="66" width="30" height="28" style="fill: none; stroke: var(--dim)"/>
  <text x="559" y="84" text-anchor="middle" class="m" style="font-size: 15px">u<tspan style="font-size: 11px" dy="3">3</tspan></text>
  <rect x="574" y="66" width="30" height="28" style="fill: none; stroke: var(--dim)"/>
  <text x="589" y="84" text-anchor="middle" class="m" style="font-size: 15px">u<tspan style="font-size: 11px" dy="3">4</tspan></text>
  <rect x="604" y="66" width="30" height="28" style="fill: none; stroke: var(--dim)"/>
  <text x="619" y="84" text-anchor="middle" class="m" style="font-size: 15px">…<tspan style="font-size: 11px" dy="3"></tspan></text>
  <path d="M487,99 v6 H541 v-6" class="ln" style="stroke-width: 1.2"/>
  <text x="514" y="120" text-anchor="middle" class="muted" style="font-size: 13px; font-size: 12px">jitter</text>
  <path d="M547,99 v6 H601 v-6" class="ln" style="stroke-width: 1.2"/>
  <text x="574" y="120" text-anchor="middle" class="muted" style="font-size: 13px; font-size: 12px">lens</text>
  <text x="619" y="120" text-anchor="middle" class="muted" style="font-size: 13px; font-size: 12px">path</text>
</svg>
<figcaption>The random numbers behind one sample of one pixel, with antialiasing on.</figcaption>
</figure>

Neighbouring pixels have nearly equal indices. `mixBits` turns them into unrelated seeds, so their noise does not form patterns. `pcg32` then produces the stream, and `next1D` and `next2D` take one or two numbers in \([0, 1)\) from it.

## Files

- `src/sampler/sampler.cuh`
- `src/render/render_pixel.cuh`

## API

[`Sampler`](../api/sampling.md#api-Sampler), [`pcg32`](../api/sampling.md#api-pcg32), [`mixBits`](../api/sampling.md#api-mixBits).

All entries: [Sampling API](../api/sampling.md).
