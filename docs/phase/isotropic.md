# Isotropic

## Description

Light scatters equally in all directions:

$$
p(\omega_o, \omega_i) = \frac{1}{4\pi}
$$

\(\omega_i\) is sampled uniformly on the sphere, so \(p / \text{pdf} = 1\). This is the default when a medium has no `<phase>`.

<figure class="diagram">
<svg class="dg" role="img" viewBox="0 0 560 222" aria-label="Twelve evenly spaced example directions radiate from the center of a sphere. Dashed arrows point into the far hemisphere.">
  <circle cx="280" cy="110" r="91" fill="var(--note)" stroke="var(--muted)"/>
  <ellipse class="thin" cx="280" cy="110" rx="91" ry="26"/>
  <ellipse class="thin" cx="280" cy="110" rx="33" ry="91"/>
  <g class="acc dash" style="stroke-width: 1.5; opacity: .55" marker-end="url(#dg-arrow-acc)">
    <path d="M280 110 L290.8 191.9"/>
    <path d="M280 110 L344.0 116.8"/>
    <path d="M280 110 L204.6 159.4"/>
    <path d="M280 110 L290.8 37.9"/>
    <path d="M280 110 L250.8 119.0"/>
    <path d="M280 110 L204.6 64.2"/>
  </g>
  <g class="acc" style="stroke-width: 1.6" marker-end="url(#dg-arrow-acc)">
    <path d="M280 110 L355.4 155.8"/>
    <path d="M280 110 L309.2 101.0"/>
    <path d="M280 110 L355.4 60.6"/>
    <path d="M280 110 L269.2 182.1"/>
    <path d="M280 110 L269.2 28.1"/>
    <path d="M280 110 L216.0 103.2"/>
  </g>
  <path class="ln" d="M43 110 H178" marker-end="url(#dg-arrow)"/>
  <text x="110" y="96" text-anchor="middle">Incoming light</text>
  <circle cx="280" cy="110" r="3.5"/>
  <text x="411" y="115" class="m">p = 1 / (4π)</text>
</svg>
<figcaption>Each sample picks one direction over the whole sphere. Equal solid angles have equal probability, including on the far side (dashed arrows). The arrows show example directions.</figcaption>
</figure>

## Files

- `src/phase/isotropic.cuh`

## API

[`IsotropicPhaseFunction`](../api/media.md#api-IsotropicPhaseFunction).

All entries: [Participating media API](../api/media.md).

## Renders

<figure>
<img alt="Futaba" src="../images/ganesha_isotropic.jpg"/>
<figcaption>The Ganesha scan filled with an isotropic medium behind a glass surface, lit mostly by the area light behind it. The scene and medium are the same as in the <a href="henyey-greenstein.html">Henyey–Greenstein</a> figure, with \(g = 0\). Model scanned by Wenzel Jakob.</figcaption>
</figure>
