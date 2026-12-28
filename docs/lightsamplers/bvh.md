# BVH light sampler

## Description

A tree over the lights, after [Conty Estevez and Kulla 2018](https://fpsunflower.github.io/ckulla/data/many-lights-hpg2018.pdf). Unlike [power sampling](power.md), the choice depends on the shading point: near lights that face it are picked more often than far ones or ones that face away.

Each leaf is one light: a triangle of an [area light](../emitters/area.md), a point light or a spot light. Each inner node bounds the lights below it. Sampling starts at the root and picks one child at a time, in proportion to an estimate of how much light it sends to the shading point.

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 290" role="img" text-anchor="middle" aria-label="Six lights in nested boxes and the matching tree, with branch widths for a shading point">
  <rect x="19.7" y="17.0" width="293.8" height="199.0" style="fill: var(--accent); fill-opacity: 0.07; stroke: var(--accent); stroke-width: 1.4"/>
  <rect x="25.7" y="23.0" width="124.3" height="164.8" style="fill: var(--accent); fill-opacity: 0.07; stroke: var(--accent); stroke-width: 1.4"/>
  <rect x="31.7" y="29.0" width="112.3" height="58.5" style="fill: var(--accent); fill-opacity: 0.07; stroke: var(--accent); stroke-width: 1.4"/>
  <rect x="188.2" y="28.7" width="119.3" height="181.3" style="fill: var(--accent); fill-opacity: 0.07; stroke: var(--accent); stroke-width: 1.4"/>
  <rect x="249.0" y="61.7" width="52.5" height="142.3" style="fill: var(--accent); fill-opacity: 0.07; stroke: var(--accent); stroke-width: 1.4"/>
  <path d="M50.7,68.5 L73.3,55.5" class="ln" style="stroke-width: 4"/>
  <path d="M63.0,63.7 L71.5,78.5" class="ln" style="stroke-width: 1.2" marker-end="url(#dg-arrow)"/>
  <text x="56.5" y="56.5" class="label">A</text>
  <path d="M99.0,48.0 L125.0,48.0" class="ln" style="stroke-width: 4"/>
  <path d="M112.0,50.0 L112.0,67.0" class="ln" style="stroke-width: 1.2" marker-end="url(#dg-arrow)"/>
  <text x="112.0" y="41.0" class="label">B</text>
  <path d="M63.7,162.8 L68.3,137.2" class="ln" style="stroke-width: 4"/>
  <path d="M68.0,150.3 L84.7,153.3" class="ln" style="stroke-width: 1.2" marker-end="url(#dg-arrow)"/>
  <text x="55.2" y="152.1" class="label">C</text>
  <path d="M213.2,53.7 L238.8,58.3" class="ln" style="stroke-width: 4"/>
  <path d="M225.7,58.0 L222.7,74.7" class="ln" style="stroke-width: 1.2" marker-end="url(#dg-arrow)"/>
  <text x="227.9" y="49.2" class="label">D</text>
  <path d="M269.5,80.7 L282.5,103.3" class="ln" style="stroke-width: 4"/>
  <path d="M274.3,93.0 L259.5,101.5" class="ln" style="stroke-width: 1.2" marker-end="url(#dg-arrow)"/>
  <text x="285.5" y="90.5" class="label">E</text>
  <path d="M268.0,159.0 L268.0,185.0" class="ln" style="stroke-width: 4"/>
  <path d="M266.0,172.0 L249.0,172.0" class="ln" style="stroke-width: 1.2" marker-end="url(#dg-arrow)"/>
  <text x="279.0" y="176.0" class="label">F</text>
  <path d="M116,262 H220" class="ln" style="stroke: var(--muted)"/>
  <path d="M490.0,34.0 L430.0,90.0" class="acc" style="stroke-width: 3.5"/>
  <path d="M430.0,90.0 L394.0,146.0" class="acc" style="stroke-width: 2.5"/>
  <path d="M394.0,146.0 L370.0,202.0" class="acc" style="stroke-width: 1.8"/>
  <path d="M394.0,146.0 L418.0,202.0" class="acc" style="stroke-width: 1.9"/>
  <path d="M430.0,90.0 L466.0,146.0" class="acc" style="stroke-width: 2.2"/>
  <path d="M490.0,34.0 L550.0,90.0" class="acc" style="stroke-width: 3.9"/>
  <path d="M550.0,90.0 L514.0,146.0" class="acc" style="stroke-width: 1.9"/>
  <path d="M550.0,90.0 L586.0,146.0" class="acc" style="stroke-width: 3.2"/>
  <path d="M586.0,146.0 L562.0,202.0" class="acc" style="stroke-width: 1.9"/>
  <path d="M586.0,146.0 L610.0,202.0" class="acc" style="stroke-width: 2.5"/>
  <circle cx="370.0" cy="202.0" r="13" style="fill: var(--page)"/>
  <rect x="357.0" y="189.0" width="26" height="26" class="light-mesh"/>
  <text x="370.0" y="206.0" class="label">A</text>
  <circle cx="418.0" cy="202.0" r="13" style="fill: var(--page)"/>
  <rect x="405.0" y="189.0" width="26" height="26" class="light-mesh"/>
  <text x="418.0" y="206.0" class="label">B</text>
  <circle cx="394.0" cy="146.0" r="13" style="fill: var(--page)"/>
  <circle cx="394.0" cy="146.0" r="13" class="light-selected"/>
  <circle cx="466.0" cy="146.0" r="13" style="fill: var(--page)"/>
  <rect x="453.0" y="133.0" width="26" height="26" class="light-mesh"/>
  <text x="466.0" y="150.0" class="label">C</text>
  <circle cx="430.0" cy="90.0" r="13" style="fill: var(--page)"/>
  <circle cx="430.0" cy="90.0" r="13" class="light-selected"/>
  <circle cx="514.0" cy="146.0" r="13" style="fill: var(--page)"/>
  <rect x="501.0" y="133.0" width="26" height="26" class="light-mesh"/>
  <text x="514.0" y="150.0" class="label">D</text>
  <circle cx="562.0" cy="202.0" r="13" style="fill: var(--page)"/>
  <rect x="549.0" y="189.0" width="26" height="26" class="light-mesh"/>
  <text x="562.0" y="206.0" class="label">E</text>
  <circle cx="610.0" cy="202.0" r="13" style="fill: var(--page)"/>
  <rect x="597.0" y="189.0" width="26" height="26" class="light-mesh"/>
  <text x="610.0" y="206.0" class="label">F</text>
  <circle cx="586.0" cy="146.0" r="13" style="fill: var(--page)"/>
  <circle cx="586.0" cy="146.0" r="13" class="light-selected"/>
  <circle cx="550.0" cy="90.0" r="13" style="fill: var(--page)"/>
  <circle cx="550.0" cy="90.0" r="13" class="light-selected"/>
  <circle cx="490.0" cy="34.0" r="13" style="fill: var(--page)"/>
  <circle cx="490.0" cy="34.0" r="13" class="light-selected"/>
  <path d="M168,262 V230" class="ln" marker-end="url(#dg-arrow)"/>
  <circle cx="168" cy="262" r="4" style="fill: var(--ink)"/>
  <text x="168" y="282" class="m">x</text><text x="180" y="240" class="m">n</text>
</svg>
<figcaption>Six lights of equal power. Left: the boxes of the inner nodes. Right: the tree. Thicker branches are picked more often from \(x\).</figcaption>
</figure>

## Light bounds

`LightBounds` holds what the estimate needs, for one light or a group:

| Field | Meaning | Group |
|---|---|---|
| `box` | [Box](../math/aabb.md) around the lights | Union |
| `power` | \(E\): luminance times area for a triangle, intensity for a point or spot light | Sum |
| `normalCone` | [Cone](../math/direction-cone.md) with axis \(w\) and half-angle \(\theta_o\) that holds every normal | Union |
| `cosTheta_e` | \(\cos\theta_e\), how far from its normal a light still emits | Smallest cosine |
| `twoSided` | Emits from both sides | True if any light is |

\(E\) is not the total flux: it is the light sent along the normal, which the estimate then scales by angle and distance.

| Light | \(\theta_o\) | \(\theta_e\) |
|---|---|---|
| Triangle | \(0\) | \(\pi / 2\) |
| Point | \(\pi\) | \(\pi / 2\) |
| Spot | Beam angle | Cutoff minus beam angle |

## Building the tree

The build starts with all lights and splits them in two until one is left. It sorts the lights by their box centres along each axis and tries every position between two neighbours. The split with the lowest cost wins:

$$
\text{cost} = K_r \left[ E_L \, M_A(L) \, M_\Omega(L) + E_R \, M_A(R) \, M_\Omega(R) \right]
$$

- \(M_A\) is the surface area of the box and \(M_\Omega\) the [measure of the cone](../math/direction-cone.md#measure). Lights end up together when they are close and face the same way.
- \(K_r\) is the longest side of the parent's box over its side along the split axis. It avoids thin boxes.

If no split has a usable cost, for example when all lights are points at the same place, one light is split off from the rest. Lights with no power stay out of the tree.

## Importance

The estimate for a node seen from a point \(x\) with shading normal \(n\) is

$$
I(x, n) = \frac{E \, |\cos\theta_i'|}{d^2} \cdot
\begin{cases}
\cos\theta' & \theta' < \theta_e \\
0 & \text{otherwise}
\end{cases}
$$

$$
\theta' = \max(\theta - \theta_o - \theta_u,\; 0)
\qquad
\theta_i' = \max(\theta_i - \theta_u,\; 0)
$$

- \(d\) is the distance to the centre of the box, at least half the radius of its bounding sphere.
- \(\theta\) is the angle between the cone axis \(w\) and the direction from the centre to \(x\). For two-sided lights the closer of \(w\) and \(-w\) counts.
- \(\theta_i\) is the angle between that direction and the line along \(n\), at most \(\pi / 2\).
- \(\theta_u\) is the half-angle of the bounding sphere seen from \(x\), and \(\pi\) inside it.

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 400" role="img" text-anchor="middle" aria-label="The angles used by the importance estimate, at the centre of the box and at the shading point">
  <circle cx="125" cy="275" r="90" class="ln dash" style="stroke: var(--muted); stroke-width: 1.2"/>
  <rect x="53" y="221.0" width="144" height="108.0" class="light-mesh"/>
  <path d="M125,275 L179.7,124.6 A160,160 0 0 0 111.1,115.6 Z" style="fill: var(--accent); fill-opacity: 0.1"/>
  <path d="M125,275 L238.1,161.9 A160,160 0 0 0 179.7,124.6 Z" style="fill: var(--accent); fill-opacity: 0.22"/>
  <path d="M238.1,161.9 A160,160 0 0 0 179.7,124.6" style="fill: none; stroke: var(--accent); stroke-width: 3"/>
  <path d="M125,275 L281.6,242.3 A160,160 0 0 0 238.1,161.9 Z" style="fill: #3f9b5f; fill-opacity: 0.22"/>
  <path d="M281.6,242.3 A160,160 0 0 0 238.1,161.9" style="fill: none; stroke: #3f9b5f; stroke-width: 3"/>
  <path d="M125,275 L285.0,275.0 A160,160 0 0 0 281.6,242.3 Z" style="fill: var(--warn); fill-opacity: 0.22"/>
  <path d="M285.0,275.0 A160,160 0 0 0 281.6,242.3" style="fill: none; stroke: var(--warn); stroke-width: 3"/>
  <path d="M565,275 L507.5,175.4 A115,115 0 0 0 452.4,251.5 Z" style="fill: #3f9b5f; fill-opacity: 0.22"/>
  <path d="M507.5,175.4 A115,115 0 0 0 452.4,251.5" style="fill: none; stroke: #3f9b5f; stroke-width: 3"/>
  <path d="M565,275 L452.4,251.5 A115,115 0 0 0 450.0,275.0 Z" style="fill: var(--warn); fill-opacity: 0.22"/>
  <path d="M452.4,251.5 A115,115 0 0 0 450.0,275.0" style="fill: none; stroke: var(--warn); stroke-width: 3"/>
  <path d="M125,275 L111.1,115.6" class="ln" style="stroke-width: 1.2"/>
  <path d="M125,275 L238.1,161.9" class="ln" style="stroke-width: 1.2"/>
  <path d="M125,275 L281.6,242.3" class="ln" style="stroke-width: 1.2; stroke: var(--muted)"/>
  <path d="M125,275 H565" class="ln" style="stroke: var(--muted); stroke-width: 1.2"/>
  <path d="M565,275 L143.4,186.9" class="ln" style="stroke-width: 1.2; stroke: var(--muted); stroke-dasharray: 5 4"/>
  <path d="M125,275 L213.2,32.6" class="ln" style="stroke-width: 2" marker-end="url(#dg-arrow)"/>
  <path d="M565,275 L462.5,97.5" class="ln" style="stroke-width: 2" marker-end="url(#dg-arrow)"/>
  <path d="M513.0,305.0 L617.0,245.0" class="ln"/>
  <path d="M343.0,275.0 A218,218 0 0 0 199.6,70.1" class="ln" marker-start="url(#dg-arrow)" marker-end="url(#dg-arrow)"/>
  <path d="M479.0,126.0 A172,172 0 0 0 393.0,275.0" class="ln" marker-start="url(#dg-arrow)" marker-end="url(#dg-arrow)"/>
  <text x="317.5" y="146.2" class="m" style="font-size: 18px; fill: var(--ink)">θ</text>
  <text x="221.2" y="130.0" class="m" style="font-size: 18px; fill: var(--accent)">θ<tspan dy="4" font-size="12">o</tspan></text>
  <text x="280.7" y="194.7" class="m" style="font-size: 18px; fill: #3f9b5f">θ′</text>
  <text x="304.0" y="262.5" class="m" style="font-size: 18px; fill: var(--warn)">θ<tspan dy="4" font-size="12">u</tspan></text>
  <text x="400.5" y="186.0" class="m" style="font-size: 18px; fill: var(--ink)">θ<tspan dy="4" font-size="12">i</tspan></text>
  <text x="456.6" y="202.2" class="m" style="font-size: 18px; fill: #3f9b5f">θ′<tspan dy="4" font-size="12">i</tspan></text>
  <text x="431.5" y="269.6" class="m" style="font-size: 18px; fill: var(--warn)">θ<tspan dy="4" font-size="12">u</tspan></text>
  <text x="218.7" y="23.5" class="m" style="font-size: 18px; fill: var(--ink)">w</text>
  <text x="454.5" y="89.6" class="m" style="font-size: 18px; fill: var(--ink)">n</text>
  <circle cx="125" cy="275" r="4" style="fill: var(--ink)"/>
  <circle cx="565" cy="275" r="4" style="fill: var(--ink)"/>
  <text x="582" y="298" class="m" style="font-size: 18px">x</text>
  <text x="368" y="298" class="m" style="font-size: 18px">d</text>
  <text x="125" y="388" class="muted">box and bounding sphere</text>
</svg>
<figcaption>Taking \(\theta_o\) (blue) and \(\theta_u\) (red) off \(\theta\) leaves \(\theta'\) (green). At \(x\), taking \(\theta_u\) off \(\theta_i\) leaves \(\theta_i'\).</figcaption>
</figure>

\(\theta'\) is therefore a lower bound on the angle between any normal in the node and the direction to \(x\), and \(\theta_i'\) does the same for the shading normal. A node gets zero only if none of its lights can reach \(x\). Inside the bounding sphere both cosines are 1.

The factor \(|\cos\theta_i'|\) lowers lights at grazing angles to the surface. It treats both sides of the surface alike, since light from behind matters for transmission. In a [medium](../media/index.md) there is no surface, so \(n\) is zero and the factor is 1.

## Sampling

At an inner node with children \(L\) and \(R\), the walk picks one in proportion to its importance:

$$
P_L = \frac{I_L}{I_L + I_R}
\qquad
P_R = \frac{I_R}{I_L + I_R} = 1 - P_L
$$

Every importance is seen from the same point \(x\) with normal \(n\). \(RL\) is the left child of \(R\):

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 508" role="img" text-anchor="middle" aria-label="A tree with one path lit from the root to a light. The path goes right, then left, then through hidden levels, then right. Each lit branch shows its probability and its bit, and the bits together form the bit trail.">
  <path d="M313.1,42.8 L197.7,102.8" class="ln" style="stroke: var(--muted); stroke-width: 1.3"/>
  <path d="M493.9,125.0 L555.4,182.4" class="ln" style="stroke: var(--muted); stroke-width: 1.3"/>
  <path d="M377.1,319.9 L325.7,375.2" class="ln" style="stroke: var(--muted); stroke-width: 1.3"/>
  <path d="M346.9,42.8 L462.3,102.8" class="acc" style="stroke-width: 3" marker-end="url(#dg-arrow-acc)"/>
  <path d="M466.1,125.0 L404.6,182.4" class="acc" style="stroke-width: 3" marker-end="url(#dg-arrow-acc)"/>
  <path d="M402.9,319.9 L454.3,375.2" class="acc" style="stroke-width: 3" marker-end="url(#dg-arrow-acc)"/>
  <path d="M168.7,127.3 L146.0,158.0" class="ln" style="stroke: var(--muted); stroke-width: 1.3"/>
  <circle cx="144" cy="167" r="2" style="fill: var(--muted)"/>
  <circle cx="144" cy="178" r="2" style="fill: var(--muted)"/>
  <circle cx="144" cy="189" r="2" style="fill: var(--muted)"/>
  <path d="M191.3,127.3 L214.0,158.0" class="ln" style="stroke: var(--muted); stroke-width: 1.3"/>
  <circle cx="216" cy="167" r="2" style="fill: var(--muted)"/>
  <circle cx="216" cy="178" r="2" style="fill: var(--muted)"/>
  <circle cx="216" cy="189" r="2" style="fill: var(--muted)"/>
  <path d="M558.7,211.3 L536.0,242.0" class="ln" style="stroke: var(--muted); stroke-width: 1.3"/>
  <circle cx="534" cy="251" r="2" style="fill: var(--muted)"/>
  <circle cx="534" cy="262" r="2" style="fill: var(--muted)"/>
  <circle cx="534" cy="273" r="2" style="fill: var(--muted)"/>
  <path d="M581.3,211.3 L604.0,242.0" class="ln" style="stroke: var(--muted); stroke-width: 1.3"/>
  <circle cx="606" cy="251" r="2" style="fill: var(--muted)"/>
  <circle cx="606" cy="262" r="2" style="fill: var(--muted)"/>
  <circle cx="606" cy="273" r="2" style="fill: var(--muted)"/>
  <path d="M390.0,216.0 L390.0,226.0" class="acc" style="stroke-width: 3"/>
  <circle cx="390" cy="236" r="2.6" style="fill: var(--accent)"/>
  <circle cx="390" cy="247" r="2.6" style="fill: var(--accent)"/>
  <circle cx="390" cy="258" r="2.6" style="fill: var(--accent)"/>
  <circle cx="390" cy="269" r="2.6" style="fill: var(--accent)"/>
  <path d="M390.0,276.0 L390.0,286.0" class="acc" style="stroke-width: 3"/>
  <circle cx="330" cy="34" r="19" class="light-selected"/>
  <text x="330.0" y="38.0">root</text>
  <circle cx="180" cy="112" r="19" class="light-mesh"/>
  <text x="180.0" y="116.0" class="m">I<tspan dy="4" font-size="10">L</tspan><tspan dy="-4">​</tspan></text>
  <circle cx="480" cy="112" r="19" class="light-selected"/>
  <text x="480.0" y="116.0" class="m">I<tspan dy="4" font-size="10">R</tspan><tspan dy="-4">​</tspan></text>
  <circle cx="390" cy="196" r="19" class="light-selected"/>
  <text x="390.0" y="200.0" class="m">I<tspan dy="4" font-size="10">RL</tspan><tspan dy="-4">​</tspan></text>
  <circle cx="570" cy="196" r="19" class="light-mesh"/>
  <text x="570.0" y="200.0" class="m">I<tspan dy="4" font-size="10">RR</tspan><tspan dy="-4">​</tspan></text>
  <circle cx="390" cy="306" r="19" class="light-selected"/>
  <text x="390.0" y="310.0" class="m" style="font-size: 13px">I<tspan dy="4" font-size="10">c</tspan><tspan dy="2" font-size="8">k−1</tspan><tspan dy="-6">​</tspan></text>
  <rect x="286" y="376" width="48" height="32" class="light-mesh"/>
  <text x="310.0" y="396.0" class="m">I<tspan dy="4" font-size="10">s</tspan><tspan dy="2" font-size="8">k</tspan><tspan dy="-6">​</tspan></text>
  <rect x="446" y="376" width="48" height="32" class="light-selected"/>
  <text x="470.0" y="396.0" class="m">I<tspan dy="4" font-size="10">c</tspan><tspan dy="2" font-size="8">k</tspan><tspan dy="-6">​</tspan></text>
  <text x="206.0" y="49.0" class="m">I<tspan dy="4" font-size="10">L</tspan><tspan dy="-4">​</tspan></text>
  <path d="M182 56 H230" class="ln" style="stroke-width: 1.2"/>
  <text x="206.0" y="72.0" class="m">I<tspan dy="4" font-size="10">L</tspan><tspan dy="-4">​</tspan> + I<tspan dy="4" font-size="10">R</tspan><tspan dy="-4">​</tspan></text>
  <text x="454.0" y="49.0" class="m">I<tspan dy="4" font-size="10">R</tspan><tspan dy="-4">​</tspan></text>
  <path d="M430 56 H478" class="acc" style="stroke-width: 1.2"/>
  <text x="454.0" y="72.0" class="m">I<tspan dy="4" font-size="10">L</tspan><tspan dy="-4">​</tspan> + I<tspan dy="4" font-size="10">R</tspan><tspan dy="-4">​</tspan></text>
  <text x="376.0" y="135.0" class="m">I<tspan dy="4" font-size="10">RL</tspan><tspan dy="-4">​</tspan></text>
  <path d="M344 142 H408" class="acc" style="stroke-width: 1.2"/>
  <text x="376.0" y="158.0" class="m">I<tspan dy="4" font-size="10">RL</tspan><tspan dy="-4">​</tspan> + I<tspan dy="4" font-size="10">RR</tspan><tspan dy="-4">​</tspan></text>
  <text x="588.0" y="135.0" class="m">I<tspan dy="4" font-size="10">RR</tspan><tspan dy="-4">​</tspan></text>
  <path d="M556 142 H620" class="ln" style="stroke-width: 1.2"/>
  <text x="588.0" y="158.0" class="m">I<tspan dy="4" font-size="10">RL</tspan><tspan dy="-4">​</tspan> + I<tspan dy="4" font-size="10">RR</tspan><tspan dy="-4">​</tspan></text>
  <text x="294.0" y="335.0" class="m">I<tspan dy="4" font-size="10">s</tspan><tspan dy="2" font-size="8">k</tspan><tspan dy="-6">​</tspan></text>
  <path d="M262 342 H326" class="ln" style="stroke-width: 1.2"/>
  <text x="294.0" y="358.0" class="m">I<tspan dy="4" font-size="10">c</tspan><tspan dy="2" font-size="8">k</tspan><tspan dy="-6">​</tspan> + I<tspan dy="4" font-size="10">s</tspan><tspan dy="2" font-size="8">k</tspan><tspan dy="-6">​</tspan></text>
  <text x="486.0" y="335.0" class="m">I<tspan dy="4" font-size="10">c</tspan><tspan dy="2" font-size="8">k</tspan><tspan dy="-6">​</tspan></text>
  <path d="M454 342 H518" class="acc" style="stroke-width: 1.2"/>
  <text x="486.0" y="358.0" class="m">I<tspan dy="4" font-size="10">c</tspan><tspan dy="2" font-size="8">k</tspan><tspan dy="-6">​</tspan> + I<tspan dy="4" font-size="10">s</tspan><tspan dy="2" font-size="8">k</tspan><tspan dy="-6">​</tspan></text>
  <text x="376.0" y="98.0" class="m" style="fill: var(--accent)">b<tspan dy="4" font-size="10">0</tspan><tspan dy="-4">​</tspan> = 1</text>
  <text x="480.0" y="184.0" class="m" style="fill: var(--accent)">b<tspan dy="4" font-size="10">1</tspan><tspan dy="-4">​</tspan> = 0</text>
  <text x="390.0" y="378.0" class="m" style="fill: var(--accent)">b<tspan dy="4" font-size="10">k−1</tspan><tspan dy="-4">​</tspan> = 1</text>
  <text x="20.0" y="38.0" class="muted" text-anchor="start">depth 0</text>
  <text x="20.0" y="116.0" class="muted" text-anchor="start">depth 1</text>
  <text x="20.0" y="200.0" class="muted" text-anchor="start">depth 2</text>
  <text x="20.0" y="310.0" class="muted" text-anchor="start">depth k−1</text>
  <text x="20.0" y="396.0" class="muted" text-anchor="start">depth k</text>
  <text x="236.0" y="472.0" class="label" text-anchor="end">bitTrail</text>
  <rect x="250" y="452" width="48" height="30" class="light-selected"/>
  <text x="274.0" y="472.0" class="label">1</text>
  <text x="274.0" y="498.0" class="muted" style="font-size: 10px">bit k−1</text>
  <rect x="298" y="452" width="48" height="30" class="light-selected"/>
  <text x="322.0" y="472.0" class="label">⋯</text>
  <rect x="346" y="452" width="48" height="30" class="light-selected"/>
  <text x="370.0" y="472.0" class="label">0</text>
  <text x="370.0" y="498.0" class="muted" style="font-size: 10px">bit 1</text>
  <rect x="394" y="452" width="48" height="30" class="light-selected"/>
  <text x="418.0" y="472.0" class="label">1</text>
  <text x="418.0" y="498.0" class="muted" style="font-size: 10px">bit 0</text>
</svg>
<figcaption>The path to one light, in blue. Each branch shows its probability. The bit trail stores the turns, 1 for right and 0 for left, with the first turn in bit 0.</figcaption>
</figure>

For a light at depth \(k\), let \(c_i\) be the node on its path at depth \(i\) and \(s_i\) the sibling of \(c_i\). The probability of the light is

$$
p(\text{light} \mid x, n) = \prod_{i=1}^{k} \frac{I_{c_i}(x, n)}{I_{c_i}(x, n) + I_{s_i}(x, n)}
$$

The two branches of a node add up to 1, so the probabilities of all lights do too, unless the walk can reach a node where [neither child has any importance](#no-light).

### One random number

A single \(u \in [0, 1)\) is enough for the whole walk:

$$
u' =
\begin{cases}
\dfrac{u}{P_L} & u < P_L \quad \text{(go left)} \\[3ex]
\dfrac{u - P_L}{1 - P_L} & u \ge P_L \quad \text{(go right)}
\end{cases}
$$

Given that \(L\) was picked, \(u\) is uniform in \([0, P_L)\), so \(u'\) is uniform in \([0, 1)\) again. The same holds for \(R\) and \([P_L, 1)\).

### No light

If \(I_L + I_R = 0\), neither child can light \(x\) and the sampler returns no light. This happens when a group looks useful but none of its lights are. It adds noise but no bias, since those lights contribute nothing.

### Bit trail

`pmf` needs the same product for a given triangle, so each triangle stores its path as bits \(b_i\), with \(b_i = 1\) if the path goes right at depth \(i\):

$$
p = \prod_{i=0}^{k-1}
\begin{cases}
P_L^{(i)} & b_i = 0 \\
1 - P_L^{(i)} & b_i = 1
\end{cases}
$$

\(P_L^{(i)}\) is the left probability at the node reached at depth \(i\), and the root is depth 0. Point and spot lights need no trail, since a ray cannot hit them. `pmf` has to get the same \(x\) and \(n\) as `sample`, or the MIS weights are wrong.

### Triangles

The tree picks a triangle, not just an emitter. `AreaEmitter` then samples a point on that triangle, and the factor \(1 / N_\text{tri}\) leaves its [density](../emitters/area.md#density).

### Environment light

An [environment map](../emitters/envmap.md) has no position, so it is not in the tree. It is picked first with probability \(p_\text{env} = 1/2\), or 1 if the tree is empty. Otherwise the walk starts with

$$
u' = \frac{u - p_\text{env}}{1 - p_\text{env}}
$$

and the probability of every light in the tree is multiplied by \(1 - p_\text{env}\).

## Limits

- Occlusion is ignored, as in the other samplers.
- Lights behind an opaque surface are still picked.
- A bit trail has 32 bits, so `pmf` is only right for triangles at most 32 levels deep. The build does not check this.
- Every light sample walks down the tree, and so does `pmf`. A frame takes longer than with the other samplers, which pays off when there are many lights.
- The paper's adaptive splitting, which samples several lights per point, is not implemented.

## Files

- `src/lightsamplers/light_bvh.cuh`
- `src/core/direction_cone.cuh`
- `src/scene/scene_upload.cpp` (`uploadLightBVH`)

## API

[`BVHLightSampler`](../api/lightsamplers.md#api-BVHLightSampler), [`LightBVHNode`](../api/lightsamplers.md#api-LightBVHNode), [`LightBounds`](../api/lightsamplers.md#api-LightBounds), [`DirectionCone`](../api/math.md#api-DirectionCone).

All entries: [Light samplers API](../api/lightsamplers.md).

## Renders

<figure>
<div class="compare">
<img alt="Power" src="../images/lightsampler_power_4spp.jpg"/>
<img alt="BVH" src="../images/lightsampler_bvh_4spp.jpg"/>
</div>
<figcaption>Zero Day, 283 area lights, 4 samples per pixel. Left: power, right: BVH.</figcaption>
</figure>
