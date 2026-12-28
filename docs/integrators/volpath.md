# Volumetric path tracer

## Description

The [path tracer](path.md) extended with [participating media](../media/index.md). The path keeps the index of the medium it is in, starting from the medium at the ray origin (see [medium interfaces](../media/interfaces.md)), and updates it whenever it crosses a shape that has a [medium interface](../media/interfaces.md).

## Free flight in a homogeneous medium

Each step samples a free-flight distance before the surface is handled:

1. Choose a colour channel \(c\) with probability \(\tfrac{1}{3}\).
2. Sample the distance from that channel's transmittance:

$$
t = -\frac{\ln(1 - \xi)}{\sigma_{t,c}}
$$

If \(t\) is shorter than the distance to the surface, the path scatters there. Otherwise it reaches the surface.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 202" aria-label="Two rays in a homogeneous medium. One scatters before the surface and the other reaches the surface before its sampled distance.">
  <rect x="42" y="28" width="336" height="151" fill="var(--note)"/>
  <path class="ln" d="M378 27 V180"/>
  <text x="378" y="18" text-anchor="middle">Surface</text>
  <path class="thin dash" d="M212 85 H378 M378 151 H489"/>
  <g class="acc" marker-end="url(#dg-arrow-acc)">
    <path d="M42 85 H212"/>
    <path d="M212 85 L280 39"/>
    <path d="M42 151 H378"/>
  </g>
  <circle cx="212" cy="85" r="4" fill="var(--warn)"/>
  <circle cx="378" cy="151" r="4"/>
  <circle cx="489" cy="151" r="4" fill="var(--page)" stroke="var(--muted)"/>
  <text x="59" y="70">Scatter first</text>
  <text x="59" y="136">Reach surface first</text>
  <text x="212" y="106" text-anchor="middle">Sampled distance</text>
  <text x="490" y="175" text-anchor="middle">Unused sample</text>
</svg>
<figcaption>The nearest surface limits the flight. A shorter sampled distance gives a scattering point and a new direction. Otherwise the tracer handles the surface and discards the rest of the sampled flight.</figcaption>
</figure>

Any channel could have produced \(t\), so its density is the average over the channels. The throughput is multiplied by

$$
\begin{aligned}
\text{scatter:} \quad & \frac{\sigma_s\,T(t)}{\frac{1}{3}\sum_c \sigma_{t,c}\,T_c(t)} \\[1.2em]
\text{surface:} \quad & \frac{T(t_\text{surface})}{\frac{1}{3}\sum_c T_c(t_\text{surface})}
\end{aligned}
$$

In a grey medium these are simply \(\sigma_s/\sigma_t\) and 1.

## Tracking in a grid medium

In a [grid medium](../media/heterogeneous.md) the free-flight distance has no closed form. The medium finds it by tracking: `Medium::sample` serves the path, and `Medium::transmittance` serves shadow rays.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 235" aria-label="Delta tracking passes through two null events and scatters at the third candidate. Ratio tracking multiplies one factor per candidate along a straight shadow ray.">
  <rect x="124" y="18" width="330" height="196" rx="5" fill="var(--note)"/>
  <path fill="var(--active)" d="M171 18 H405 V214 H171 Z"/>
  <path fill="var(--fog)" d="M277 18 H356 V214 H277 Z"/>
  <text x="10" y="73">Delta tracking</text>
  <text x="10" y="164">Ratio tracking</text>
  <path class="ln" d="M111 69 H322"/>
  <path class="acc" d="M322 69 L390 26" marker-end="url(#dg-arrow-acc)"/>
  <path class="ln dash" d="M111 160 H488" marker-end="url(#dg-arrow)"/>
  <g fill="var(--page)" stroke="var(--warn)" stroke-width="1.5">
    <circle cx="186" cy="69" r="4"/>
    <circle cx="250" cy="69" r="4"/>
    <circle cx="322" cy="69" r="4" fill="var(--warn)"/>
  </g>
  <g fill="var(--ink)">
    <circle cx="186" cy="160" r="3"/>
    <circle cx="250" cy="160" r="3"/>
    <circle cx="322" cy="160" r="3"/>
  </g>
  <g text-anchor="middle">
    <text x="218" y="52">Null events</text>
    <text x="322" y="91">Scatter</text>
    <text x="186" y="116" class="m">σ<tspan dy="4" font-size="10">n</tspan><tspan dy="-4">(p</tspan><tspan dy="4" font-size="10">1</tspan><tspan dy="-4">)</tspan></text>
    <path class="ln" style="stroke-width: 1.2" d="M164 124 H208 M183 130 H191"/>
    <text x="186" y="142" class="m">σ</text>
    <text x="250" y="116" class="m">σ<tspan dy="4" font-size="10">n</tspan><tspan dy="-4">(p</tspan><tspan dy="4" font-size="10">2</tspan><tspan dy="-4">)</tspan></text>
    <path class="ln" style="stroke-width: 1.2" d="M228 124 H272 M247 130 H255"/>
    <text x="250" y="142" class="m">σ</text>
    <text x="322" y="116" class="m">σ<tspan dy="4" font-size="10">n</tspan><tspan dy="-4">(p</tspan><tspan dy="4" font-size="10">3</tspan><tspan dy="-4">)</tspan></text>
    <path class="ln" style="stroke-width: 1.2" d="M300 124 H344 M319 130 H327"/>
    <text x="322" y="142" class="m">σ</text>
  </g>
  <text x="496" y="165" class="m">T</text>
  <path class="ln" style="stroke-width: 1.2" d="M164 170 Q164 177 172 177 H246 Q254 177 254 184 Q254 177 262 177 H336 Q344 177 344 170"/>
  <text x="254" y="200" text-anchor="middle"><tspan class="m">T</tspan> = product of the factors</text>
</svg>
<figcaption>For comparison, both rays use the same candidate positions. Delta tracking samples a scattering event or a null event at each point. Ratio tracking keeps the shadow ray straight and multiplies the factors: \(T = \prod_i \sigma_n(p_i)/\bar\sigma\).</figcaption>
</figure>

### Delta tracking

Tentative collisions are sampled with a majorant \(\bar\sigma\). It is one value for all channels, at least \(\sigma_t\) everywhere in the current block of the [majorant grid](../api/media.md#api-MajorantGrid). The null coefficient makes up the difference:

$$
\sigma_n(p) = \bar\sigma - \sigma_t(p)
$$

At each tentative collision the path scatters with probability \(P_s\), based on the averages over the channels, and otherwise continues through a null collision:

$$
P_s = \frac{\operatorname{avg}(\sigma_s)}{\operatorname{avg}(\sigma_s) + \operatorname{avg}(\sigma_n)}
$$

The throughput is multiplied by

$$
\text{scatter:} \quad \frac{\sigma_s(p)}{\bar\sigma\,P_s}
\qquad\qquad
\text{null:} \quad \frac{\sigma_n(p)}{\bar\sigma\,(1 - P_s)}
$$

Both are 1 for a grey medium with albedo 1. Absorption is not sampled, only accounted for in these weights. This is a form of spectral tracking (Kutz et al. 2017) without the absorption event.

### Ratio tracking

Shadow rays never scatter. Each tentative collision multiplies the transmittance by \(\sigma_n(p)/\bar\sigma\).

## Lighting at a scattering point

The path samples the [phase function](../phase/index.md) for its next direction. Next event estimation works as at surfaces, with the phase function in place of the BSDF and the same MIS weights.

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 366" role="img" aria-label="Overview of the volumetric path tracer in a grid medium, with the expression used at each null collision, at the scattering point, for the phase sample, along the shadow ray and at the light">
  <rect x="80" y="46" width="390" height="236" rx="40" style="fill: var(--accent); fill-opacity: 0.1; stroke: var(--accent); stroke-dasharray: 5 4"/>
  <ellipse cx="240" cy="160" rx="120" ry="48" style="fill: var(--accent); fill-opacity: 0.12"/>
  <ellipse cx="295" cy="164" rx="62" ry="29" style="fill: var(--accent); fill-opacity: 0.15"/>
  <text x="122" y="38" text-anchor="start" style="fill: var(--ink)">grid medium</text>
  <path d="M10,170 H336" class="ln"/>
  <text x="10" y="160" text-anchor="start" style="fill: var(--ink)">path</text>
  <path d="M135,160 q0,-6 6,-6 H154 q6,0 6,-6 q0,6 6,6 H179 q6,0 6,6" class="ln" style="stroke-width: 1.2"/>
  <foreignObject x="120" y="111" width="80" height="34" style="overflow: visible"><div style="height: 34px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 12px; color: var(--ink)">\(-\dfrac{\ln(1-\xi)}{\bar\sigma}\)</div></foreignObject>
  <path d="M340,170 L398,100" class="acc" marker-end="url(#dg-arrow-acc)"/>
  <text x="385" y="70" text-anchor="middle" style="fill: var(--accent)">phase sample</text>
  <foreignObject x="320" y="77" width="130" height="18" style="overflow: visible"><div style="height: 18px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 12px; color: var(--accent)">\(\omega_i \sim p(\omega_o, \omega_i)\)</div></foreignObject>
  <path d="M340,170 L584,75" class="ln dash" style="stroke: var(--muted)" marker-end="url(#dg-arrow)"/>
  <circle cx="385" cy="152.5" r="2.8" style="fill: var(--ink)"/>
  <circle cx="425" cy="136.9" r="2.8" style="fill: var(--ink)"/>
  <circle cx="458" cy="124.1" r="2.8" style="fill: var(--ink)"/>
  <circle cx="594" cy="71" r="6" style="fill: var(--warn)"/>
  <text x="594" y="14" text-anchor="middle" style="fill: var(--ink)">light sample</text>
  <foreignObject x="564" y="23" width="60" height="34" style="overflow: visible"><div style="height: 34px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 12px; color: var(--ink)">\(\dfrac{L_e}{p_\text{light}}\)</div></foreignObject>
  <text x="556" y="142" text-anchor="middle" style="fill: var(--ink)">shadow ray</text>
  <foreignObject x="491" y="152" width="130" height="40" style="overflow: visible"><div style="height: 40px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 12px; color: var(--ink)">\(T = \displaystyle\prod_i \frac{\sigma_n(p_i)}{\bar\sigma}\)</div></foreignObject>
  <path d="M185,178 V200" class="thin" style="stroke: var(--warn)"/>
  <path d="M340,178 V200" class="thin" style="stroke: var(--warn)"/>
  <circle cx="135" cy="170" r="4.5" style="fill: var(--page); stroke: var(--warn); stroke-width: 1.5"/>
  <circle cx="185" cy="170" r="4.5" style="fill: var(--page); stroke: var(--warn); stroke-width: 1.5"/>
  <circle cx="250" cy="170" r="4.5" style="fill: var(--page); stroke: var(--warn); stroke-width: 1.5"/>
  <circle cx="295" cy="170" r="4.5" style="fill: var(--page); stroke: var(--warn); stroke-width: 1.5"/>
  <circle cx="340" cy="170" r="5" style="fill: var(--warn)"/>
  <text x="185" y="214" text-anchor="middle" style="fill: var(--ink)">null collision</text>
  <foreignObject x="135" y="221" width="100" height="16" style="overflow: visible"><div style="height: 16px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 11px; color: var(--muted)">\(\text{probability } 1 - P_s\)</div></foreignObject>
  <foreignObject x="120" y="239" width="130" height="36" style="overflow: visible"><div style="height: 36px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 12px; color: var(--ink)">\(\beta \leftarrow \beta\,\dfrac{\sigma_n(p)}{\bar\sigma\,(1 - P_s)}\)</div></foreignObject>
  <text x="345" y="214" text-anchor="middle" style="fill: var(--ink)">scattering</text>
  <foreignObject x="295" y="221" width="100" height="16" style="overflow: visible"><div style="height: 16px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 11px; color: var(--muted)">\(\text{probability } P_s\)</div></foreignObject>
  <foreignObject x="280" y="239" width="130" height="36" style="overflow: visible"><div style="height: 36px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 12px; color: var(--ink)">\(\beta \leftarrow \beta\,\dfrac{\sigma_s(p)}{\bar\sigma\,P_s}\)</div></foreignObject>
  <text x="320" y="314" text-anchor="middle" style="fill: var(--ink)">light added at the scattering point</text>
  <foreignObject x="120" y="324" width="400" height="36" style="overflow: visible"><div style="height: 36px; display: flex; align-items: center; justify-content: center; white-space: nowrap; line-height: 1; font-size: 14px; color: var(--ink)">\(L \leftarrow L + \beta\;p(\omega_o, \omega_\text{light})\;w_\text{light}\;T\;\dfrac{L_e}{p_\text{light}}\)</div></foreignObject>
</svg>
<figcaption>One step of the path in a grid medium. \(\beta\) is the throughput and \(w_\text{light}\) the <a href="path.html#multiple-importance-sampling">MIS weight</a>. The brace marks the distance to the next tentative collision. The dots on the shadow ray are the points \(p_i\) of ratio tracking.</figcaption>
</figure>

A shadow ray multiplies the transmittance of every medium it crosses. What it does at a surface depends on the surface:

| Surface | Shadow ray |
|---|---|
| Null boundary | Passes through |
| [Masked](../bsdfs/mask.md) | Passes through with probability \(1 - \alpha\) |
| Any other | Blocked, as in Mitsuba |

Light therefore reaches a medium inside glass only through BSDF sampling. Null boundaries do not count towards the path depth.

## Files

- `src/integrator/volpath.cuh`
- `src/medium/homogeneous.cuh`, `src/medium/grid_medium.cuh`

## API

[`VolPath`](../api/integrators.md#api-VolPath), [`Medium`](../api/media.md#api-Medium).

All entries: [Integrators API](../api/integrators.md).

## Renders

<figure>
<img alt="Futaba" src="../images/ganesha_hg.jpg"/>
<figcaption>Two Ganesha scans filled with the same homogeneous medium behind glass, with Henyey–Greenstein \(g = -0.9\) (left) and \(g = 0.9\) (right), lit mostly by the area light behind them. See <a href="../phase/henyey-greenstein.html">Henyey–Greenstein</a>.</figcaption>
</figure>
