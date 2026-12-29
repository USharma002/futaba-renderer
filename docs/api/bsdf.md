# BSDFs API

## *struct* futaba::**BSDF** <span class="src">bsdfs/bsdf.cuh</span> { #api-BSDF .api data-toc-label="BSDF" }

The BSDF at one surface point, built by `Scene::bsdf()`. Each call creates the model for `type` and converts between world space and the model's local frame. With `twoSided`, directions below the surface are mirrored to the front.

*field* **type** : [BSDFType](#api-BSDFType)
:   Which model to create

*field* **frame** : [Frame](math.md#api-Frame)
:   Shading frame, after normal or bump mapping

*field* **twoSided** : bool
:   

*field* **material** : const [Material](#api-Material)\*
:   The remaining parameters

*field* **albedo, specularReflectance** : [Color3f](math.md#api-Vector3)
:   Values at the hit, with textures looked up

**sample**(wo, bs, u) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `wo` ([Vector3f](math.md#api-Vector3)): World-space outgoing direction
    - **Parameter** `bs` ([BSDFSample](#api-BSDFSample)&): Receives wi (world space), pdf, eta, flags
    - **Parameter** `u` ([Point2f](math.md#api-Point3)): Uniform sample
    - **Returns** → [Color3f](math.md#api-Vector3): Sample weight f(wo, wi) \|cos θ<sub>i</sub>\| / pdf; zero if no sample

**eval**(wo, wi) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `wo, wi` ([Vector3f](math.md#api-Vector3)): World-space directions
    - **Returns** → [Color3f](math.md#api-Vector3): f(wo, wi) \|cos θ<sub>i</sub>\|, the BSDF times the cosine of wi with the shading normal; zero for delta lobes

**pdf**(wo, wi) → float
:   - **Parameter** `wo, wi` ([Vector3f](math.md#api-Vector3)): World-space directions
    - **Returns** → float: Solid-angle density of sample() choosing wi; zero for delta lobes

**flags**() → [BxDFFlags](#api-BxDFFlags)
:   - **Returns** → [BxDFFlags](#api-BxDFFlags): Flags of every lobe of the model

## *struct* futaba::**BSDFSample** <span class="src">bsdfs/bsdf_sample.cuh</span> { #api-BSDFSample .api data-toc-label="BSDFSample" }

Result of BSDF sampling.

*field* **wi** : [Vector3f](math.md#api-Vector3)
:   Sampled direction

*field* **pdf** : float
:   Solid-angle density; 0 if sampling failed

*field* **eta** : float
:   Relative IOR η<sub>i</sub>/η<sub>t</sub> of a refraction, 1 otherwise

*field* **flags** : [BxDFFlags](#api-BxDFFlags)
:   Lobe that was sampled

**is_valid**() → bool
:   - **Returns** → bool: pdf > 0

**isReflection, isTransmission, isSpecular**() → bool
:   

## *struct* futaba::**BxDFFlags** <span class="src">bsdfs/bsdf_sample.cuh</span> { #api-BxDFFlags .api data-toc-label="BxDFFlags" }

Bit set of lobe properties, as in pbrt-v4: reflection, transmission, diffuse, glossy, specular.

**isReflective, isTransmissive, isDiffuse, isGlossy, isSpecular**() → bool
:   

**isNonSpecular**() → bool
:   - **Returns** → bool: True for diffuse or glossy lobes; NEE is used only then

## **BSDF models** <span class="src">bsdfs/*.cuh</span> { #api-BSDF-models .api data-toc-label="BSDF models" }

Every model has the same three functions, in the local frame. `Diffuse`, `DiffuseTransmission`, `Mirror`, `Conductor`, `RoughConductor`, `Plastic`, `RoughPlastic`, `Dielectric`, `RoughDielectric`, `ThinDielectric`, `Principled`, `Microfacet`, `NullBSDF`.

**sample**(wo, bs, s2) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `wo` ([Vector3f](math.md#api-Vector3)): Local outgoing direction
    - **Parameter** `bs` ([BSDFSample](#api-BSDFSample)&): Output, wi in the local frame
    - **Parameter** `s2` ([Point2f](math.md#api-Point3)): Uniform sample
    - **Returns** → [Color3f](math.md#api-Vector3): f \|cos θ<sub>i</sub>\| / pdf

**eval**(wo, wi) → [Color3f](math.md#api-Vector3)
:   - **Parameter** `wo, wi` ([Vector3f](math.md#api-Vector3)): Local directions
    - **Returns** → [Color3f](math.md#api-Vector3): f(wo, wi)

**pdf**(wo, wi) → float
:   - **Parameter** `wo, wi` ([Vector3f](math.md#api-Vector3)): Local directions
    - **Returns** → float: Density of sample()

## *struct* futaba::**MicrofacetDistribution** <span class="src">bsdfs/microfacet_distribution.cuh</span> { #api-MicrofacetDistribution .api data-toc-label="MicrofacetDistribution" }

Beckmann or GGX distribution of microfacet normals, shared by the rough models.

*field* **type** : [MicrofacetType](#api-MicrofacetType)
:   MICROFACET_BECKMANN or MICROFACET_GGX

*field* **alphaU, alphaV** : float
:   Roughness along the tangent and bitangent

**D**(wh) → float
:   - **Parameter** `wh` ([Vector3f](math.md#api-Vector3)): Microfacet normal
    - **Returns** → float: Normal distribution, normalized so its projected area integrates to 1

**G1**(wv, wh) → float
:   - **Parameter** `wv` ([Vector3f](math.md#api-Vector3)): Direction
    - **Parameter** `wh` ([Vector3f](math.md#api-Vector3)): Microfacet normal
    - **Returns** → float: Smith masking for one direction

**G**(wi, wo, wh) → float
:   - **Parameter** `wi, wo, wh` ([Vector3f](math.md#api-Vector3))
    - **Returns** → float: G1(wi) G1(wo)

**sampleNormal**(sample) → [Vector3f](math.md#api-Vector3)
:   - **Parameter** `sample` ([Point2f](math.md#api-Point3))
    - **Returns** → [Vector3f](math.md#api-Vector3): Normal distributed as pdf()

**pdf**(wh) → float
:   - **Parameter** `wh` ([Vector3f](math.md#api-Vector3))
    - **Returns** → float: D(wh) cos θ<sub>h</sub>

## *enum* futaba::**MicrofacetType** <span class="src">materials/material.cuh</span> { #api-MicrofacetType .api data-toc-label="MicrofacetType" }

Which [microfacet distribution](#api-MicrofacetDistribution) a rough model uses.

- **Value** `MICROFACET_BECKMANN`: Beckmann
- **Value** `MICROFACET_GGX`: GGX (Trowbridge–Reitz)

## *struct* futaba::**Material** <span class="src">materials/material.cuh</span> { #api-Material .api data-toc-label="Material" }

Parameters of every BSDF type in one record, referenced by MeshInstance::materialId. Unused fields are ignored by the type.

*field* **type** : [BSDFType](#api-BSDFType)
:   

*field* **albedo** : [Color3f](math.md#api-Vector3)
:   Diffuse reflectance (diffuse, plastic, microfacet k<sub>d</sub>, diffuse transmission R); tint for mirror and dielectrics

*field* **specularReflectance, specularTransmittance** : [Color3f](math.md#api-Vector3)
:   Tints of the reflected and transmitted specular lobes; specularTransmittance is also T of diffuse transmission

*field* **intIOR, extIOR** : float
:   Interior and exterior IOR

*field* **eta, k** : [Color3f](math.md#api-Vector3)
:   Complex IOR of conductors

*field* **alphaU, alphaV** : float
:   Roughness

*field* **distribution** : [MicrofacetType](#api-MicrofacetType)
:   

*field* **nonlinear** : bool
:   Plastic: model darkening by internal scattering

*field* **twoSided** : bool
:   

*field* **roughTransmittance, roughInternalReflectance** : float[64], float
:   Rough plastic tables

*field* **albedoTex, specularTex, normalTex, bumpTex, transmissionTex, alphaTex** : int
:   Texture ids, or −1; alphaTex is an isotropic roughness that replaces alphaU and alphaV

*field* **metallic, roughness, anisotropic, specTint, specTrans, sheen, sheenTint, flatness, clearcoat, clearcoatGloss** : float
:   [Disney principled](../bsdfs/principled.md) parameters; the base colour is albedo and `eta` is intIOR

*field* **metallicTex, roughnessTex, anisotropicTex, specTintTex, specTransTex, sheenTex, sheenTintTex, flatnessTex, clearcoatTex, clearcoatGlossTex** : int
:   Texture ids of the principled parameters, or −1

*field* **bumpScale** : float
:   

*field* **opacity, opacityTex** : float, int
:   [Mask](../bsdfs/mask.md) opacity: the probability that a ray stops at the surface

**hasMask**() → bool
:   True if the opacity is textured or below 1

## *enum* futaba::**BSDFType** <span class="src">materials/material.cuh</span> { #api-BSDFType .api data-toc-label="BSDFType" }

Which [BSDF model](#api-BSDF-models) a [Material](#api-Material) uses.

- **Value** `BSDF_ID_DIFFUSE`: [Diffuse](../bsdfs/diffuse.md)
- **Value** `BSDF_ID_DIELECTRIC`: [Dielectric](../bsdfs/dielectric.md)
- **Value** `BSDF_ID_MIRROR`: [Mirror](../bsdfs/mirror.md)
- **Value** `BSDF_ID_CONDUCTOR`: [Conductor](../bsdfs/conductor.md)
- **Value** `BSDF_ID_ROUGH_CONDUCTOR`: [Rough conductor](../bsdfs/roughconductor.md)
- **Value** `BSDF_ID_PLASTIC`: [Plastic](../bsdfs/plastic.md)
- **Value** `BSDF_ID_ROUGH_PLASTIC`: [Rough plastic](../bsdfs/roughplastic.md)
- **Value** `BSDF_ID_ROUGH_DIELECTRIC`: [Rough dielectric](../bsdfs/roughdielectric.md)
- **Value** `BSDF_ID_THIN_DIELECTRIC`: [Thin dielectric](../bsdfs/thindielectric.md)
- **Value** `BSDF_ID_MICROFACET`: [Microfacet](../bsdfs/microfacet.md)
- **Value** `BSDF_ID_NULL`: [Null](../bsdfs/null.md)
- **Value** `BSDF_ID_DIFFUSE_TRANSMISSION`: [Diffuse transmission](../bsdfs/diffusetransmission.md)
- **Value** `BSDF_ID_PRINCIPLED`: [Disney principled](../bsdfs/principled.md)

## **futaba::normalMapFrame**(si, c) → [Frame](math.md#api-Frame) <span class="src">bsdfs/normal_map.cuh</span> { #api-normalMapFrame .api data-toc-label="normalMapFrame" }

- **Parameter** `si` ([SurfaceInteraction](gpu-scene.md#api-SurfaceInteraction)): Surface point
- **Parameter** `c` ([Color3f](math.md#api-Vector3)): Colour of the [normal map](../features/normalmap.md) at `si.uv`
- **Returns** → [Frame](math.md#api-Frame): Shading frame with the map's normal

## **futaba::bumpMapFrame**(si, heightMap, scale) → [Frame](math.md#api-Frame) <span class="src">bsdfs/bump_map.cuh</span> { #api-bumpMapFrame .api data-toc-label="bumpMapFrame" }

- **Parameter** `si` ([SurfaceInteraction](gpu-scene.md#api-SurfaceInteraction)): Surface point
- **Parameter** `heightMap` ([Texture](textures.md#api-Texture)): Heights of the [bump map](../features/bumpmap.md)
- **Parameter** `scale` (float): Multiplies the height
- **Returns** → [Frame](math.md#api-Frame): Shading frame of the raised surface; `si.frame` if the mesh has no texture coordinates

## **futaba::precomputeRoughPlastic**(m) <span class="src">bsdfs/rough_plastic.cuh</span> { #api-precomputeRoughPlastic .api data-toc-label="precomputeRoughPlastic" }

Fills the coat transmittance table over cos θ and the coat's internal reflectance.

- **Parameter** `m` ([Material](#api-Material)&): A rough plastic material
