# Disney principled

## Description

One material for most surfaces, from plastic and painted metal to frosted glass, controlled by a few artist-friendly parameters. It follows Burley's Disney model ([2012](https://media.disneyanimation.com/uploads/production/publication_asset/48/asset/s2012_pbs_disney_brdf_notes_v3.pdf), [2015](https://blog.selfshadow.com/publications/s2015-shading-course/burley/s2015_pbs_disney_bsdf_notes.pdf)) as formulated in [UCSD CSE 272, homework 1](https://cseweb.ucsd.edu/~tzli/cse272/wi2023/homework1.pdf).

The material is a weighted sum of five lobes:

<figure class="diagram">
<svg aria-label="The lobes of the principled material and their weights" class="dg tex" role="img" style="max-width: 836px" viewBox="0 10 836 322">
<path class="ln" d="M148,40 H258 Q268,40 268,50 V60 Q268,70 278,70"></path>
<path class="ln" d="M148,100 H258 Q268,100 268,90 V80 Q268,70 278,70 H295" marker-end="url(#dg-arrow)"></path>
<path class="ln" d="M415,70 H694 Q706,70 706,82 V173" marker-end="url(#dg-arrow)"></path>
<path class="ln" d="M415,128 H694 Q706,128 706,140"></path>
<path class="ln" d="M415,186 H693" marker-end="url(#dg-arrow)"></path>
<path class="ln" d="M415,244 H694 Q706,244 706,232"></path>
<path class="ln" d="M415,302 H694 Q706,302 706,290 V199" marker-end="url(#dg-arrow)"></path>
<path class="ln" d="M719,186 H748" marker-end="url(#dg-arrow)"></path>
<circle class="cls" cx="706" cy="186" r="13"></circle>
<path class="ln" d="M699,186 H713 M706,179 V193"></path>
<rect class="cls" height="38" rx="6" width="140" x="8" y="21"></rect>
<rect class="cls" height="38" rx="6" width="140" x="8" y="81"></rect>
<rect class="hdr" height="38" rx="6" width="120" x="295" y="51"></rect>
<rect class="hdr" height="38" rx="6" width="120" x="295" y="109"></rect>
<rect class="hdr" height="38" rx="6" width="120" x="295" y="167"></rect>
<rect class="hdr" height="38" rx="6" width="120" x="295" y="225"></rect>
<rect class="hdr" height="38" rx="6" width="120" x="295" y="283"></rect>
<rect class="hdr" height="46" rx="6" width="80" x="748" y="163"></rect>
<g text-anchor="middle">
<text x="78" y="45"><tspan class="var">f</tspan><tspan class="sub" dy="4">baseDiffuse</tspan></text>
<text x="78" y="105"><tspan class="var">f</tspan><tspan class="sub" dy="4">subsurface</tspan></text>
<text x="355" y="75"><tspan class="var">f</tspan><tspan class="sub" dy="4">diffuse</tspan></text>
<text x="355" y="133"><tspan class="var">f</tspan><tspan class="sub" dy="4">metal</tspan></text>
<path d="M337.5,118 L341.5,114.5 L345.5,118" style="fill: none; stroke: var(--ink); stroke-width: 1.1"></path>
<text x="355" y="191"><tspan class="var">f</tspan><tspan class="sub" dy="4">clearcoat</tspan></text>
<text x="355" y="249"><tspan class="var">f</tspan><tspan class="sub" dy="4">sheen</tspan></text>
<text x="355" y="307"><tspan class="var">f</tspan><tspan class="sub" dy="4">glass</tspan></text>
<text x="788" y="191"><tspan class="var">f</tspan><tspan class="sub" dy="4">disney</tspan></text>
<text class="weight" x="207" y="32">1 − flatness</text>
<text class="weight" x="207" y="92">flatness</text>
<text class="weight" x="555" y="62">(1 − metallic) · (1 − spec_trans)</text>
<text class="weight" x="555" y="120">1 − spec_trans · (1 − metallic)</text>
<text class="weight" x="555" y="178">0.25 · clearcoat</text>
<text class="weight" x="555" y="236">(1 − metallic) · sheen</text>
<text class="weight" x="555" y="294">(1 − metallic) · spec_trans</text>
</g>
</svg>
<figcaption>Each lobe is scaled by the weight on its line, then all five are added.</figcaption>
</figure>

Inside the object only the glass lobe remains.

The equations below are the homework's, in its notation: \(\omega_\text{in}\) points to the camera, \(\omega_\text{out}\) to the light, and \(h\) is the half vector between them. Other pages call these \(\omega_o\), \(\omega_i\) and \(\omega_h\). Each \(f\) includes the cosine \(|n \cdot \omega_\text{out}|\), which `Principled::eval` leaves to its caller.

### Diffuse

A blend of two models by `flatness`. The base model darkens smooth surfaces and brightens rough ones at grazing angles:

$$
\begin{aligned}
f_\text{baseDiffuse} &= \frac{\text{baseColor}}{\pi}\,F_D(\omega_\text{in})\,F_D(\omega_\text{out})\,|n \cdot \omega_\text{out}| \\[2.5ex]
F_D(\omega) &= 1 + (F_{D90} - 1)(1 - |n \cdot \omega|)^5 \\[2.5ex]
F_{D90} &= \frac{1}{2} + 2 \cdot \text{roughness} \cdot |h \cdot \omega_\text{out}|^2
\end{aligned}
$$

The subsurface model approximates light scattering just below the surface, which looks flatter:

$$
\begin{aligned}
f_\text{subsurface} &= \frac{1.25\,\text{baseColor}}{\pi} \left( F_{SS}(\omega_\text{in})\,F_{SS}(\omega_\text{out}) \left( \frac{1}{|n \cdot \omega_\text{in}| + |n \cdot \omega_\text{out}|} - 0.5 \right) + 0.5 \right) |n \cdot \omega_\text{out}| \\[2.5ex]
F_{SS}(\omega) &= 1 + (F_{SS90} - 1)(1 - |n \cdot \omega|)^5 \\[2.5ex]
F_{SS90} &= \text{roughness} \cdot |h \cdot \omega_\text{out}|^2
\end{aligned}
$$

### Metal

An anisotropic GGX reflection. It also provides the white highlight of non-metals:

$$
\begin{aligned}
\hat{f}_\text{metal} &= \frac{\hat{F}_m D_m G_m}{4\,|n \cdot \omega_\text{in}|}
\end{aligned}
$$

The Fresnel term goes from \(C_0\) head-on to white at grazing angles:

$$
\begin{aligned}
\hat{F}_m &= C_0 + (1 - C_0)\bigl(1 - (h \cdot \omega_\text{out})\bigr)^5 \\[1.5ex]
C_0 &= R_0(\eta)(1 - \text{metallic})\,K_s + \text{metallic} \cdot \text{baseColor} \\[1.5ex]
K_s &= (1 - \text{specularTint}) + \text{specularTint} \cdot C_\text{tint} \\[1.5ex]
C_\text{tint} &= \text{baseColor} / \text{luminance}(\text{baseColor}) \\[1.5ex]
R_0(\eta) &= \frac{(\eta - 1)^2}{(\eta + 1)^2}
\end{aligned}
$$

The homework also multiplies \(R_0(\eta)\) by `specular`. Here `specular` sets \(\eta\) instead.

The normal distribution is GGX, with \(h^l\) the half vector in the shading frame. `anisotropic` stretches the highlight by giving the two tangent directions different roughness:

$$
\begin{aligned}
D_m &= \frac{1}{\pi \alpha_x \alpha_y \left( \dfrac{(h^l_x)^2}{\alpha_x^2} + \dfrac{(h^l_y)^2}{\alpha_y^2} + (h^l_z)^2 \right)^2} \\[2.5ex]
\text{aspect} &= \sqrt{1 - 0.9\,\text{anisotropic}} \\[1.5ex]
\alpha_x &= \max(\alpha_\text{min}, \text{roughness}^2 / \text{aspect}) \\[1.5ex]
\alpha_y &= \max(\alpha_\text{min}, \text{roughness}^2 \cdot \text{aspect})
\end{aligned}
$$

with \(\alpha_\text{min} = 0.0001\). The shadowing term is Smith's, with \(\omega_l\) the direction in the shading frame:

$$
\begin{aligned}
G_m &= G(\omega_\text{in})\,G(\omega_\text{out}) \\[1.5ex]
G(\omega) &= \frac{1}{1 + \Lambda(\omega)} \\[2.5ex]
\Lambda(\omega) &= \frac{\sqrt{1 + \dfrac{(\omega_l.x \cdot \alpha_x)^2 + (\omega_l.y \cdot \alpha_y)^2}{\omega_l.z^2}} - 1}{2}
\end{aligned}
$$

### Clearcoat

A thin, colourless coat. It has the form of the metal lobe, with its own three terms:

$$
\begin{aligned}
f_\text{clearcoat} &= \frac{F_c D_c G_c}{4\,|n \cdot \omega_\text{in}|} \\[2.5ex]
F_c &= R_0(\eta = 1.5) + \bigl(1 - R_0(\eta = 1.5)\bigr)(1 - |h \cdot \omega_\text{out}|)^5 \\[2.5ex]
D_c &= \frac{\alpha_g^2 - 1}{\pi \log(\alpha_g^2) \left( 1 + (\alpha_g^2 - 1)(h^l_z)^2 \right)} \\[2.5ex]
\alpha_g &= (1 - \text{clearcoatGloss}) \cdot 0.1 + \text{clearcoatGloss} \cdot 0.001
\end{aligned}
$$

\(D_c\) has a longer tail than GGX. \(G_c\) is \(G_m\) with a fixed \(\alpha_x = \alpha_y = 0.25\).

### Sheen

Extra reflection at grazing angles, for cloth:

$$
\begin{aligned}
f_\text{sheen} &= C_\text{sheen}\,(1 - |h \cdot \omega_\text{out}|)^5\,|n \cdot \omega_\text{out}| \\[1.5ex]
C_\text{sheen} &= (1 - \text{sheenTint}) + \text{sheenTint} \cdot C_\text{tint}
\end{aligned}
$$

### Glass

[Rough dielectric](roughdielectric.md) with GGX and the roughness of the metal lobe, tinted by the base colour:

$$
f_\text{glass} =
\begin{cases}
\dfrac{\text{baseColor}\,F_g D_g G_g}{4\,|n \cdot \omega_\text{in}|} & \text{if } (n_g \cdot \omega_\text{in})(n_g \cdot \omega_\text{out}) > 0 \\[3ex]
\dfrac{\sqrt{\text{baseColor}}\,(1 - F_g) D_g G_g\,|(h \cdot \omega_\text{out})(h \cdot \omega_\text{in})|}{|n \cdot \omega_\text{in}|\,(h \cdot \omega_\text{in} + \eta\,h \cdot \omega_\text{out})^2} & \text{otherwise}
\end{cases}
$$

\(D_g\) and \(G_g\) are those of the metal lobe, and \(F_g\) is the exact Fresnel equation:

$$
\begin{aligned}
F_g &= \frac{1}{2}\left(R_s^2 + R_p^2\right) \\[2.5ex]
R_s &= \frac{h \cdot \omega_\text{in} - \eta\,h \cdot \omega_\text{out}}{h \cdot \omega_\text{in} + \eta\,h \cdot \omega_\text{out}} \\[2.5ex]
R_p &= \frac{\eta\,h \cdot \omega_\text{in} - h \cdot \omega_\text{out}}{\eta\,h \cdot \omega_\text{in} + h \cdot \omega_\text{out}}
\end{aligned}
$$

The square root is there because light refracts twice on its way through an object, which gives the full base colour in total.

## Sampling

One lobe is chosen with a probability proportional to its weight in the sum:

| Lobe | Direction |
|---|---|
| Diffuse | Cosine-weighted hemisphere |
| Metal | Reflect about a GGX normal |
| Clearcoat | Reflect about a normal drawn from \(D_c\) |
| Glass | As [rough dielectric](roughdielectric.md) |

Sheen is smooth and usually weak, so the other lobes cover it. From inside, glass is always chosen.

Whichever lobe was picked, the density is the mixture of all four, and the sample weight uses the sum of all five:

$$
p(\omega_\text{out}) = \sum_j P_j\,p_j(\omega_\text{out})
$$

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `base_color` | color or texture | 0.5 | Colour of the diffuse, metal and glass lobes |
| `metallic` | float or texture | 0 | 0 for non-metals, 1 for metals |
| `roughness` | float or texture | 0.5 | Squared to give GGX's alpha |
| `anisotropic` | float or texture | 0 | Stretches the highlight, as on brushed metal |
| `spec_trans` | float or texture | 0 | 1 for glass |
| `eta` | float | 1.5 | Index of refraction |
| `specular` | float | 0.5 | Sets `eta` through \(R_0(\eta) = 0.08\,\text{specular}\) when `eta` is not given |
| `spec_tint` | float or texture | 0 | Tints the highlight of non-metals |
| `flatness` | float or texture | 0 | Blends in the subsurface model |
| `sheen` | float or texture | 0 | Strength of the sheen |
| `sheen_tint` | float or texture | 0.5 | Tints the sheen |
| `clearcoat` | float or texture | 0 | Strength of the coat |
| `clearcoat_gloss` | float or texture | 0 | Sharpness of the coat's highlight |

In the [viewer](../rendering/viewer.md), Ctrl + click an object to edit these while it renders.

## Files

- `src/bsdfs/principled.cuh`
- `src/bsdfs/rough_dielectric.cuh`
- `src/bsdfs/microfacet_distribution.cuh`

## API

[`Principled`](../api/bsdf.md#api-BSDF-models), [`RoughDielectric`](../api/bsdf.md#api-BSDF-models), [`MicrofacetDistribution`](../api/bsdf.md#api-MicrofacetDistribution).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

Mitsuba's `principled` uses the same formulas for the diffuse, subsurface, metal and sheen lobes:

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_principled_diffuse_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_principled_diffuse_ref.jpg"/>
</div>
<figcaption>Diffuse, roughness 1. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_principled_subsurface_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_principled_subsurface_ref.jpg"/>
</div>
<figcaption>Subsurface, flatness 1. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_principled_metal_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_principled_metal_ref.jpg"/>
</div>
<figcaption>Metal, roughness 0.4, anisotropic 0.5. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_principled_sheen_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_principled_sheen_ref.jpg"/>
</div>
<figcaption>Sheen 1 on a black base. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

The other parts differ by design, because Futaba follows the homework:

- **Highlight of non-metals:** Futaba uses Schlick's approximation, Mitsuba the exact Fresnel term.
- **Clearcoat:** Mitsuba leaves out the division by \(4\,|n \cdot \omega_\text{in}|\,|n \cdot \omega_\text{out}|\).
- **Glass:** Futaba tints the reflection by the base colour, Mitsuba leaves it white. Light reflected inside the object is tinted each time, so Futaba's coloured glass is darker.

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_principled_clearcoat_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_principled_clearcoat_ref.jpg"/>
</div>
<figcaption>Clearcoat 1, gloss 0.5, on a black base. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bsdf_principled_glass_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bsdf_principled_glass_ref.jpg"/>
</div>
<figcaption>Yellow glass, roughness 0.3. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
