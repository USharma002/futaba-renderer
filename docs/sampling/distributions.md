# Discrete distributions

## Description

A discrete distribution picks entry \(i\) with probability \(w_i / \sum_j w_j\). It stores the running sum of the probabilities, the CDF, and finds the step that contains a uniform random number by binary search:

<figure class="diagram">
<svg class="dg" viewBox="0 0 620 222" role="img" aria-label="Five weights as bars, and their CDF as steps. A random u falls on the step of entry 2">
  <rect x="30" y="105.0" width="34" height="65.0" style="fill: var(--accent); fill-opacity: 0.3"/>
  <text x="47" y="188" text-anchor="middle" style="font-size: 13px; ">0</text>
  <rect x="72" y="137.5" width="34" height="32.5" style="fill: var(--accent); fill-opacity: 0.3"/>
  <text x="89" y="188" text-anchor="middle" style="font-size: 13px; ">1</text>
  <rect x="114" y="40.0" width="34" height="130.0" style="fill: var(--accent); fill-opacity: 0.75"/>
  <text x="131" y="188" text-anchor="middle" style="font-size: 13px; ">2</text>
  <rect x="156" y="121.2" width="34" height="48.8" style="fill: var(--accent); fill-opacity: 0.3"/>
  <text x="173" y="188" text-anchor="middle" style="font-size: 13px; ">3</text>
  <rect x="198" y="72.5" width="34" height="97.5" style="fill: var(--accent); fill-opacity: 0.3"/>
  <text x="215" y="188" text-anchor="middle" style="font-size: 13px; ">4</text>
  <path d="M24,170 H240" class="ln" style="stroke-width: 1.2"/>
  <text x="130" y="212" text-anchor="middle" style="font-size: 13px; ">weights</text>
  <text x="352" y="174" text-anchor="end" class="muted" style="font-size: 13px; ">0</text>
  <text x="352" y="44" text-anchor="end" class="muted" style="font-size: 13px; ">1</text>
  <path d="M360,170 V26" class="ln" style="stroke-width: 1.2"/><path d="M360,170 H588" class="ln" style="stroke-width: 1.2"/>
  <rect x="360" y="147.4" width="44" height="22.6" style="fill: var(--accent); fill-opacity: 0.3"/>
  <text x="382" y="188" text-anchor="middle" style="font-size: 13px; ">0</text>
  <rect x="404" y="136.1" width="44" height="11.3" style="fill: var(--accent); fill-opacity: 0.3"/>
  <text x="426" y="188" text-anchor="middle" style="font-size: 13px; ">1</text>
  <rect x="448" y="90.9" width="44" height="45.2" style="fill: var(--accent); fill-opacity: 0.75"/>
  <text x="470" y="188" text-anchor="middle" style="font-size: 13px; font-weight: 700">2</text>
  <rect x="492" y="73.9" width="44" height="17.0" style="fill: var(--accent); fill-opacity: 0.3"/>
  <text x="514" y="188" text-anchor="middle" style="font-size: 13px; ">3</text>
  <rect x="536" y="40.0" width="44" height="33.9" style="fill: var(--accent); fill-opacity: 0.3"/>
  <text x="558" y="188" text-anchor="middle" style="font-size: 13px; ">4</text>
  <path d="M360,170 V147.4 H404 V136.1 H448 V90.9 H492 V73.9 H536 V40.0 H580" class="ln"/>
  <path d="M360,98.5 H470.0" class="warn"/><path d="M470.0,98.5 V165" class="warn" marker-end="url(#dg-arrow-warn)"/>
  <text class="m" x="351" y="103.5" text-anchor="end" style="fill: var(--warn)">u</text>
  <text x="470" y="212" text-anchor="middle" style="font-size: 13px; ">CDF</text>
  <path d="M262,105 H318" class="ln" marker-end="url(#dg-arrow)"/>
</svg>
<figcaption>A random number \(u\) on the vertical axis lands on an entry's step. Larger weights have taller steps.</figcaption>
</figure>

The [power light sampler](../lightsamplers/power.md) picks lights this way with `DiscreteDistribution1D`.

## Two dimensions

`DiscreteDistribution2D` samples a grid of weights in two steps. One CDF over the row sums picks a row, and that row's own CDF picks a column:

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 186" role="img" aria-label="A grid of weights. A row is picked by its sum, then a column by its weight within that row">
  <rect x="40" y="34" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="74" y="34" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="108" y="34" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.33; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="142" y="34" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="176" y="34" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="210" y="34" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="40" y="68" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="74" y="68" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.33; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="108" y="68" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.86; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="142" y="68" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.59; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="176" y="68" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="210" y="68" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="40" y="102" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="74" y="102" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="108" y="102" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.46; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="142" y="102" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.33; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="176" y="102" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="210" y="102" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="40" y="136" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="74" y="136" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="108" y="136" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="142" y="136" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="176" y="136" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="210" y="136" width="34" height="34" style="fill: var(--accent); fill-opacity: 0.19; stroke: var(--dim); stroke-width: 0.7"/>
  <rect x="40" y="68" width="204" height="34" class="warn"/>
  <text x="142" y="22" text-anchor="middle" style="font-size: 13px; ">weights</text>
  <text x="345" y="22" text-anchor="middle" style="font-size: 13px; ">1. pick a row</text>
  <rect x="300" y="39" width="42.0" height="24" style="fill: var(--accent); fill-opacity: 0.3"/>
  <rect x="300" y="73" width="90.0" height="24" style="fill: var(--warn); fill-opacity: 0.85"/>
  <rect x="300" y="107" width="54.0" height="24" style="fill: var(--accent); fill-opacity: 0.3"/>
  <rect x="300" y="141" width="36.0" height="24" style="fill: var(--accent); fill-opacity: 0.3"/>
  <path d="M300,34 V170" class="ln" style="stroke-width: 1.2"/>
  <text x="522" y="22" text-anchor="middle" style="font-size: 13px; ">2. pick a column in it</text>
  <rect x="450" y="152.5" width="20" height="17.5" style="fill: var(--accent); fill-opacity: 0.3"/>
  <rect x="475" y="135.0" width="20" height="35.0" style="fill: var(--accent); fill-opacity: 0.3"/>
  <rect x="500" y="65.0" width="20" height="105.0" style="fill: var(--warn); fill-opacity: 0.85"/>
  <rect x="525" y="100.0" width="20" height="70.0" style="fill: var(--accent); fill-opacity: 0.3"/>
  <rect x="550" y="152.5" width="20" height="17.5" style="fill: var(--accent); fill-opacity: 0.3"/>
  <rect x="575" y="152.5" width="20" height="17.5" style="fill: var(--accent); fill-opacity: 0.3"/>
  <path d="M445,170 H600" class="ln" style="stroke-width: 1.2"/>
  <circle cx="128.4" cy="81.6" r="4" style="fill: var(--ink)"/>
</svg>
<figcaption>Bright cells are picked more often. The dot is the sampled point.</figcaption>
</figure>

The point is placed uniformly inside the cell. Its density over the unit square is \(p_\text{row} \, p_\text{col} \, W H\), for a grid of \(W \times H\) cells. [Environment maps](../emitters/envmap.md) use it to send more rays to bright pixels.

## Files

- `src/sampler/distribution.cuh`

## API

[`DiscreteDistribution1D`](../api/sampling.md#api-DiscreteDistribution1D), [`buildCDF`](../api/sampling.md#api-buildCDF), [`sampleCDF`](../api/sampling.md#api-sampleCDF), [`DiscreteDistribution2D`](../api/sampling.md#api-DiscreteDistribution2D).

All entries: [Sampling API](../api/sampling.md).
