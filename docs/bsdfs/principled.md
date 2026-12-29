# Disney principled

## Description

One material for most surfaces, from plastic and painted metal to frosted glass, controlled by a few artist-friendly parameters. It follows Burley's Disney model ([2012](https://media.disneyanimation.com/uploads/production/publication_asset/48/asset/s2012_pbs_disney_brdf_notes_v3.pdf), [2015](https://blog.selfshadow.com/publications/s2015-shading-course/burley/s2015_pbs_disney_bsdf_notes.pdf)) as formulated in [UCSD CSE 272, homework 1](https://cseweb.ucsd.edu/~tzli/cse272/wi2023/homework1.pdf).

The material is a weighted sum of five lobes:

$$
\begin{aligned}
f ={} & (1 - m)(1 - t) && f_\text{diffuse} && \text{not metal, not glass} \\
{}+{} & (1 - m)\,t && f_\text{glass} && \text{not metal, glass} \\
{}+{} & \bigl(1 - t(1 - m)\bigr) && f_\text{metal} && \text{everything except glass} \\
{}+{} & (1 - m)\,s && f_\text{sheen} && \text{added on top of non-metals} \\
{}+{} & \tfrac{1}{4}\,c && f_\text{clearcoat} && \text{added on top of everything}
\end{aligned}
$$

with \(m\) = `metallic`, \(t\) = `spec_trans`, \(s\) = `sheen` and \(c\) = `clearcoat`. Inside the object only the glass lobe remains.

Below, \(\rho\) is the base colour, \(r\) the roughness, \(\omega_h\) the half vector, and \(w(x) = (1 - x)^5\) Schlick's Fresnel weight.

### Diffuse

A blend of two models by `flatness` \(k\):

$$
f_\text{diffuse} = (1 - k)\,f_\text{base} + k\,f_\text{subsurface}
$$

The base model darkens smooth surfaces and brightens rough ones at grazing angles:

$$
\begin{aligned}
f_\text{base} &= \frac{\rho}{\pi}\,F_D(\cos\theta_i)\,F_D(\cos\theta_o) && \text{Lambertian, scaled for each direction} \\[2.5ex]
F_D(x) &= 1 + (F_{90} - 1)\,w(x) && \text{from 1 head-on to } F_{90} \text{ at grazing} \\[2.5ex]
F_{90} &= \tfrac{1}{2} + 2r\,(\omega_i \cdot \omega_h)^2 && \text{grows with roughness}
\end{aligned}
$$

The subsurface model approximates light scattering just below the surface, which looks flatter:

$$
\begin{aligned}
f_\text{subsurface} &= \frac{1.25\,\rho}{\pi} \left( S\,A + \frac{1}{2} \right) \\[2.5ex]
S &= F_{SS}(\cos\theta_i)\,F_{SS}(\cos\theta_o) && \text{one factor for each direction} \\[2.5ex]
A &= \frac{1}{\cos\theta_i + \cos\theta_o} - \frac{1}{2} && \text{brightens grazing angles} \\[2.5ex]
F_{SS}(x) &= 1 + (F_{90} - 1)\,w(x) && \text{same form as } F_D \\[2.5ex]
F_{90} &= r\,(\omega_i \cdot \omega_h)^2
\end{aligned}
$$

### Metal

An anisotropic GGX reflection. It also provides the white highlight of non-metals:

$$
\begin{aligned}
f_\text{metal} &= \frac{F\,D(\omega_h)\,G(\omega_o, \omega_i)}{4\cos\theta_o\cos\theta_i} \\[2.5ex]
F &= C_0 + (1 - C_0)\,w(\omega_i \cdot \omega_h) && \text{from } C_0 \text{ head-on to white at grazing} \\[2.5ex]
C_0 &= m\,\rho + (1 - m)\,R_0(\eta)\,K_s && \text{metals: base colour, others: weak highlight} \\[2.5ex]
R_0(\eta) &= \left(\frac{\eta - 1}{\eta + 1}\right)^2 && \text{head-on reflectance}
\end{aligned}
$$

\(K_s\) goes from white to the hue of the base colour with `spec_tint`. `anisotropic` stretches the highlight by giving the two tangent directions different roughness:

$$
\begin{aligned}
a &= \sqrt{1 - 0.9\,\text{anisotropic}} && \text{1 when isotropic} \\
\alpha_x &= r^2 / a && \text{rougher} \\
\alpha_y &= r^2 \, a && \text{smoother}
\end{aligned}
$$

### Clearcoat

A thin, colourless coat. It has the form of the metal lobe, with its own three terms:

$$
\begin{aligned}
f_\text{clearcoat} &= \frac{F_c\,D_c(\omega_h)\,G_c(\omega_o, \omega_i)}{4\cos\theta_o\cos\theta_i} \\[2.5ex]
F_c &= R_0(1.5) + \bigl(1 - R_0(1.5)\bigr)\,w(\omega_i \cdot \omega_h) && \text{fixed index of 1.5} \\[2.5ex]
D_c(\omega_h) &= \frac{\alpha_g^2 - 1}{\pi \ln(\alpha_g^2)\,\bigl(1 + (\alpha_g^2 - 1)\cos^2\theta_h\bigr)} && \text{longer tail than GGX} \\[2.5ex]
G_c &= \text{GGX shadowing} && \text{fixed roughness of 0.25}
\end{aligned}
$$

\(\alpha_g\) goes from 0.1 to 0.001 with `clearcoat_gloss`.

### Sheen

Extra reflection at grazing angles, for cloth:

$$
f_\text{sheen} = C_\text{sheen}\,w(\omega_i \cdot \omega_h)
$$

\(C_\text{sheen}\) goes from white to the hue of the base colour with `sheen_tint`.

### Glass

[Rough dielectric](roughdielectric.md) with GGX and the roughness of the metal lobe, tinted by the base colour:

$$
f_\text{glass} = f_\text{rough dielectric} \cdot
\begin{cases}
\rho & \text{reflection} \\
\sqrt{\rho} & \text{refraction}
\end{cases}
$$

The square root is there because light refracts twice on its way through an object, which gives \(\rho\) in total.

## Sampling

One lobe is chosen with a probability proportional to its weight in the sum:

| Lobe | Weight | Direction |
|---|---|---|
| Diffuse | \((1 - m)(1 - t)\) | Cosine-weighted hemisphere |
| Metal | \(1 - t(1 - m)\) | Reflect about a GGX normal |
| Clearcoat | \(c / 4\) | Reflect about a normal drawn from \(D_c\) |
| Glass | \((1 - m)\,t\) | As [rough dielectric](roughdielectric.md) |

Sheen is smooth and usually weak, so the other lobes cover it. From inside, glass is always chosen.

Whichever lobe was picked, the density is the mixture of all four, and the weight uses the full \(f\):

$$
p(\omega_i) = \sum_j P_j\,p_j(\omega_i)
$$

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| `base_color` | color or texture | 0.5 | Colour of the diffuse, metal and glass lobes |
| `metallic` | float or texture | 0 | 0 for non-metals, 1 for metals |
| `roughness` | float or texture | 0.5 | Squared to give GGX's alpha |
| `anisotropic` | float | 0 | Stretches the highlight, as on brushed metal |
| `spec_trans` | float | 0 | 1 for glass |
| `eta` | float | 1.5 | Index of refraction |
| `specular` | float | 0.5 | Sets `eta` through \(R_0(\eta) = 0.08\,\text{specular}\) when `eta` is not given |
| `spec_tint` | float | 0 | Tints the highlight of non-metals |
| `flatness` | float | 0 | Blends in the subsurface model |
| `sheen` | float | 0 | Strength of the sheen |
| `sheen_tint` | float | 0.5 | Tints the sheen |
| `clearcoat` | float | 0 | Strength of the coat |
| `clearcoat_gloss` | float | 0 | Sharpness of the coat's highlight |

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
- **Clearcoat:** Mitsuba leaves out the division by \(4\cos\theta_o\cos\theta_i\).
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
