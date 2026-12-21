# Henyey–Greenstein

## Description

The Henyey–Greenstein parameter \(g\) is the mean cosine of the [physical scattering angle](index.md) \(\alpha\). Futaba evaluates the phase function using the supplementary angle \(\theta = \pi - \alpha\).

$$
p_\text{HG}(\cos\theta) = \frac{1}{4\pi}\,\frac{1 - g^2}{\left(1 + g^2 + 2g\cos\theta\right)^{3/2}},
$$

with \(\cos\theta = \omega_o\cdot\omega_i\) and \(\omega_o\) pointing back along the incoming ray, so \(g > 0\) scatters forward, \(g < 0\) backward and \(g = 0\) is isotropic.

\(g\) can differ per colour channel, as measured media give one value for each of R, G and B. `p` returns the lobe of each channel. `sample` picks a channel with probability \(\tfrac{1}{3}\), samples its lobe exactly by inverting its CDF, and returns the density of the direction over all three channels,

$$
\text{pdf}(\omega_i) = \frac{1}{3}\sum_{c} p_\text{HG}(\cos\theta;\, g_c),
$$

since any channel could have produced it. With the same \(g\) in every channel this is the exact single-lobe sampling, with \(p / \text{pdf} = 1\).

<figure class="diagram">
<svg aria-label="Henyey-Greenstein lobes for four values of g" class="dg" role="img" viewbox="0 0 640 175">
<g fill="var(--accent)" fill-opacity="0.25" stroke="var(--accent)" stroke-width="1.5">
<path id="hg-backward" d="M28,90 C28,91.702 28.599,93.401 29.71,94.953
  30.822,96.505 32.44,97.908 34.361,99.078
  36.281,100.249 38.497,101.189 40.793,101.893
  43.089,102.598 45.461,103.07 47.755,103.356
  50.049,103.642 52.267,103.744 54.33,103.721
  56.392,103.699 58.303,103.553 60.04,103.337
  63.514,102.905 66.289,102.207 68.51,101.49
  70.731,100.773 72.415,100.029 73.76,99.339
  75.104,98.65 76.112,98.011 76.92,97.435
  78.538,96.283 79.391,95.382 80,94.651
  80.609,93.92 80.948,93.354 81.192,92.879
  81.437,92.403 81.578,92.018 81.679,91.679
  81.88,91.001 81.926,90.504 81.926,90
  81.926,89.496 81.88,88.999 81.679,88.321
  81.578,87.982 81.437,87.597 81.192,87.121
  80.948,86.646 80.609,86.08 80,85.349
  79.391,84.618 78.538,83.717 76.92,82.565
  76.112,81.989 75.104,81.35 73.76,80.661
  72.415,79.971 70.731,79.227 68.51,78.51
  66.289,77.793 63.514,77.095 60.04,76.663
  58.303,76.447 56.392,76.301 54.33,76.279
  52.267,76.256 50.049,76.358 47.755,76.644
  45.461,76.93 43.089,77.402 40.793,78.107
  38.497,78.811 36.281,79.751 34.361,80.922
  32.44,82.092 30.822,83.495 29.71,85.047
  28.599,86.599 28,88.298 28,90 Z"></path>
<circle cx="240" cy="90" r="52"></circle>
<use href="#hg-backward" transform="translate(480 0) scale(-1 1)"></use>
<path d="M612,90 C612,90.425 611.677,90.851 611.059,91.253
  610.441,91.656 609.529,92.036 608.398,92.378
  606.135,93.06 603.004,93.579 599.734,93.913
  596.464,94.248 593.075,94.405 589.987,94.448
  586.9,94.492 584.103,94.425 581.684,94.313
  576.846,94.089 573.507,93.702 571.078,93.36
  568.649,93.019 567.083,92.707 565.906,92.446
  564.729,92.185 563.95,91.97 563.35,91.79
  562.749,91.61 562.334,91.465 562.007,91.341
  561.354,91.095 561.041,90.935 560.811,90.811
  560.581,90.687 560.452,90.601 560.355,90.531
  560.259,90.462 560.199,90.411 560.153,90.369
  560.061,90.285 560.026,90.236 560,90.198
  559.948,90.122 559.943,90.091 559.936,90.064
  559.93,90.037 559.929,90.019 559.929,90
  559.929,89.981 559.93,89.963 559.936,89.936
  559.943,89.909 559.948,89.878 560,89.802
  560.026,89.764 560.061,89.715 560.153,89.631
  560.199,89.589 560.259,89.538 560.355,89.469
  560.452,89.399 560.581,89.313 560.811,89.189
  561.041,89.065 561.354,88.905 562.007,88.659
  562.334,88.535 562.749,88.39 563.35,88.21
  563.95,88.03 564.729,87.815 565.906,87.554
  567.083,87.293 568.649,86.981 571.078,86.64
  573.507,86.298 576.846,85.911 581.684,85.687
  584.103,85.575 586.9,85.508 589.987,85.552
  593.075,85.595 596.464,85.752 599.734,86.087
  603.004,86.421 606.135,86.94 608.398,87.622
  609.529,87.964 610.441,88.344 611.059,88.747
  611.677,89.149 612,89.575 612,90 Z"></path>
</g>
<g class="ln" marker-end="url(#dg-arrow)" style="stroke: var(--muted)">
<line x1="12" x2="76" y1="90" y2="90"></line><line x1="172" x2="236" y1="90" y2="90"></line><line x1="332" x2="396" y1="90" y2="90"></line><line x1="492" x2="556" y1="90" y2="90"></line>
</g>
<g text-anchor="middle">
<text class="m" x="80" y="165">g = −0.5</text><text class="m" x="240" y="165">g = 0</text>
<text class="m" x="400" y="165">g = 0.5</text><text class="m" x="560" y="165">g = 0.8</text>
</g>
</svg>
<figcaption>Light arrives from the left; each lobe is drawn to the same peak size. Positive \(g\) scatters forward, negative \(g\) backward.</figcaption>
</figure>

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 277" aria-label="Henyey–Greenstein phase density versus scattering angle for four values of g">
  <text x="54" y="15">Phase density (sr⁻¹, log scale)</text>
  <path class="thin" d="M54 62 H450 M54 126 H450 M54 190 H450 M252 24 V216"/>
  <path class="ln" d="M54 24 V216 H450"/>
  <g text-anchor="end">
    <text x="44" y="66">1</text>
    <text x="44" y="130">0.1</text>
    <text x="44" y="194">0.01</text>
  </g>
  <g text-anchor="middle">
    <text x="54" y="235">0°</text>
    <text x="153" y="235">45°</text>
    <text x="252" y="235">90°</text>
    <text x="351" y="235">135°</text>
    <text x="450" y="235">180°</text>
    <text x="252" y="261">Scattering angle α</text>
  </g>
  <path class="ln dash" d="M54 174.16 C61.3 174.16 68.7 174.06 76 173.87 C83.3 173.68 90.7 173.40 98 173.02 C105.3 172.64 112.7 172.17 120 171.60 C127.3 171.02 134.7 170.35 142 169.58 C149.3 168.80 156.7 167.93 164 166.95 C171.3 165.97 178.7 164.88 186 163.68 C193.3 162.48 200.7 161.16 208 159.73 C215.3 158.30 222.7 156.75 230 155.07 C237.3 153.39 244.7 151.59 252 149.65 C259.3 147.71 266.7 145.63 274 143.41 C281.3 141.19 288.7 138.83 296 136.32 C303.3 133.81 310.7 131.15 318 128.35 C325.3 125.55 332.7 122.61 340 119.55 C347.3 116.49 354.7 113.31 362 110.09 C369.3 106.87 376.7 103.60 384 100.44 C391.3 97.28 398.7 94.23 406 91.56 C413.3 88.88 420.7 86.60 428 85.01 C435.3 83.42 442.7 82.55 450.00000000000006 82.55 M467 86 H491"/>
  <text class="m" x="499" y="91">g = −0.5</text>
  <path class="ln" d="M54 132.35 H450 M467 116 H491"/>
  <text class="m" x="499" y="121">g = 0</text>
  <path class="acc dash" d="M54 82.55 C61.3 82.55 68.7 83.42 76 85.01 C83.3 86.60 90.7 88.88 98 91.56 C105.3 94.23 112.7 97.28 120 100.44 C127.3 103.60 134.7 106.87 142 110.09 C149.3 113.31 156.7 116.49 164 119.55 C171.3 122.61 178.7 125.55 186 128.35 C193.3 131.15 200.7 133.81 208 136.32 C215.3 138.83 222.7 141.19 230 143.41 C237.3 145.63 244.7 147.71 252 149.65 C259.3 151.59 266.7 153.39 274 155.07 C281.3 156.75 288.7 158.30 296 159.73 C303.3 161.16 310.7 162.48 318 163.68 C325.3 164.88 332.7 165.97 340 166.95 C347.3 167.93 354.7 168.80 362 169.58 C369.3 170.35 376.7 171.02 384 171.60 C391.3 172.17 398.7 172.64 406 173.02 C413.3 173.40 420.7 173.68 428 173.87 C435.3 174.06 442.7 174.16 450.00000000000006 174.16 M467 146 H491"/>
  <text class="m" x="499" y="151">g = 0.5</text>
  <path class="acc" d="M54 26.54 C61.3 26.54 68.7 35.86 76 46.34 C83.3 56.82 90.7 67.99 98 77.72 C105.3 87.44 112.7 96.04 120 103.67 C127.3 111.30 134.7 117.99 142 124.01 C149.3 130.03 156.7 135.38 164 140.24 C171.3 145.10 178.7 149.48 186 153.48 C193.3 157.48 200.7 161.11 208 164.44 C215.3 167.78 222.7 170.83 230 173.63 C237.3 176.44 244.7 179.00 252 181.37 C259.3 183.74 266.7 185.90 274 187.90 C281.3 189.89 288.7 191.71 296 193.38 C303.3 195.04 310.7 196.56 318 197.94 C325.3 199.31 332.7 200.55 340 201.67 C347.3 202.78 354.7 203.77 362 204.64 C369.3 205.51 376.7 206.26 384 206.90 C391.3 207.55 398.7 208.08 406 208.50 C413.3 208.92 420.7 209.23 428 209.44 C435.3 209.65 442.7 209.76 450.00000000000006 209.76 M467 176 H491"/>
  <text class="m" x="499" y="181">g = 0.8</text>
</svg>
</figure>

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `g` | float or colour | 0.8 | Mean cosine in \((-1, 1)\), per channel; a colour is a Futaba extension, Mitsuba 3 takes a float |

## Files

- `src/phase/hg.cuh`

## API

[`HGPhaseFunction`](../api/media.md#api-HGPhaseFunction). All entries: [Participating media API](../api/media.md).

## Renders

<figure>
<img alt="Futaba" src="../images/ganesha_hg.jpg"/>
<figcaption>The Ganesha scan filled with the same medium behind a glass surface, with (left) strong backward scattering, \(g = -0.9\), and (right) strong forward scattering, \(g = 0.9\). Most of the light comes from the area light behind the statues, so forward scattering brings more of it to the camera. After Figure 11.15 of <em>Physically Based Rendering</em>, 4th edition; scene from pbrt-v4-scenes, model scanned by Wenzel Jakob.</figcaption>
</figure>
