# Sampling API

## *struct* futaba::**Sampler** <span class="src">sampler/sampler.cuh</span> { #api-Sampler .api data-toc-label="Sampler" }

Independent random sampler on one PCG32 stream.

*field* **m_random** : pcg32
:   Generator

**Sampler**(seed)
:   - **Parameter** `seed` (uint64_t)

**next1D**() → float
:   - **Returns** → float: Uniform in [0, 1)

**next2D**() → [Point2f](math.md#api-Point3)
:   - **Returns** → [Point2f](math.md#api-Point3): Uniform in [0, 1)<sup>2</sup>

## *struct* futaba::**pcg32** <span class="src">sampler/sampler.cuh</span> { #api-pcg32 .api data-toc-label="pcg32" }

PCG32 random number generator (O'Neill).

**pcg32**(seed)
:   - **Parameter** `seed` (uint64_t)

**seed_rng**(seed)
:   - **Parameter** `seed` (uint64_t)

**nextUInt32**() → uint32_t
:   

**nextFloat**() → float
:   - **Returns** → float: Uniform in [0, 1)

## **futaba::mixBits**(v) → uint64_t <span class="src">sampler/sampler.cuh</span> { #api-mixBits .api data-toc-label="mixBits" }

- **Parameter** `v` (uint64_t)
- **Returns** → uint64_t: splitmix64 finalizer; maps nearby inputs to unrelated values

## *struct* futaba::**Warp** <span class="src">sampler/warp.cuh</span> { #api-Warp .api data-toc-label="Warp" }

Maps uniform samples on [0, 1)<sup>2</sup> to other distributions. Every function has a matching `…Pdf` that returns its density.

*static* **squareToUniformDisk**(sample) → [Point2f](math.md#api-Point3)
:   - **Parameter** `sample` ([Point2f](math.md#api-Point3))
    - **Returns** → [Point2f](math.md#api-Point3): Point on the unit disk

*static* **squareToTent**(sample) → [Point2f](math.md#api-Point3)
:   - **Parameter** `sample` ([Point2f](math.md#api-Point3))
    - **Returns** → [Point2f](math.md#api-Point3): Point from a 2D tent on [−1, 1]<sup>2</sup>

*static* **squareToUniformSphere**(sample) → [Vector3f](math.md#api-Vector3)
:   - **Parameter** `sample` ([Point2f](math.md#api-Point3))
    - **Returns** → [Vector3f](math.md#api-Vector3): Uniform direction on the sphere

*static* **squareToUniformHemisphere**(sample) → [Vector3f](math.md#api-Vector3)
:   - **Parameter** `sample` ([Point2f](math.md#api-Point3))
    - **Returns** → [Vector3f](math.md#api-Vector3): Uniform direction around +z

*static* **squareToCosineHemisphere**(sample) → [Vector3f](math.md#api-Vector3)
:   - **Parameter** `sample` ([Point2f](math.md#api-Point3))
    - **Returns** → [Vector3f](math.md#api-Vector3): Cosine-weighted direction around +z

*static* **squareToBeckmann**(sample, alpha) → [Vector3f](math.md#api-Vector3)
:   - **Parameter** `sample` ([Point2f](math.md#api-Point3))
    - **Parameter** `alpha` (float): Roughness, or alphaU, alphaV for the anisotropic overload
    - **Returns** → [Vector3f](math.md#api-Vector3): Microfacet normal distributed as D(m) cos θ<sub>m</sub>

*static* **squareToGGX**(sample, alpha) → [Vector3f](math.md#api-Vector3)
:   - **Parameter** `sample` ([Point2f](math.md#api-Point3))
    - **Parameter** `alpha` (float): Roughness, or alphaU, alphaV
    - **Returns** → [Vector3f](math.md#api-Vector3): As squareToBeckmann, for GGX

## *struct* futaba::**DiscreteDistribution1D** <span class="src">sampler/distribution.cuh</span> { #api-DiscreteDistribution1D .api data-toc-label="DiscreteDistribution1D" }

Discrete distribution over n entries, sampled by inverting its CDF.

*field* **cdf** : float\*
:   count + 1 normalized entries

*field* **count** : uint32_t
:   

*field* **sum** : float
:   Sum of the weights

**build**(weights, n)
:   - **Parameter** `weights` (const float\*): Non-negative weights
    - **Parameter** `n` (uint32_t)

**pmf**(i) → float
:   - **Parameter** `i` (uint32_t)
    - **Returns** → float: Probability of entry i

**sample**(u, pmf) → uint32_t
:   - **Parameter** `u` (float): Uniform sample
    - **Parameter** `pmf` (float&): Probability of the result (output)
    - **Returns** → uint32_t: Chosen entry

## **futaba::buildCDF**(weights, n, cdf) → float <span class="src">sampler/distribution.cuh</span> { #api-buildCDF .api data-toc-label="buildCDF" }

- **Parameter** `weights` (const float\*): Non-negative weights
- **Parameter** `n` (uint32_t)
- **Parameter** `cdf` (float\*): n + 1 entries (output), normalized; uniform if the weights sum to 0
- **Returns** → float: Sum of the weights

## **futaba::sampleCDF**(cdf, n, u, pmf) → uint32_t <span class="src">sampler/distribution.cuh</span> { #api-sampleCDF .api data-toc-label="sampleCDF" }

- **Parameter** `cdf` (const float\*): Normalized CDF, n + 1 entries
- **Parameter** `n` (uint32_t)
- **Parameter** `u` (float): Uniform sample
- **Parameter** `pmf` (float&): Probability of the result (output)
- **Returns** → uint32_t: Entry whose interval contains u

## *struct* futaba::**DiscreteDistribution2D** <span class="src">sampler/distribution.cuh</span> { #api-DiscreteDistribution2D .api data-toc-label="DiscreteDistribution2D" }

Piecewise-constant density over [0, 1)<sup>2</sup> from a row-major grid of weights. x runs along a row, y across rows, with row 0 at y = 0.

*field* **marginal** : float\*
:   height + 1 entries, CDF over rows

*field* **conditional** : float\*
:   height × (width + 1) entries; row r's CDF starts at r (width + 1)

*field* **width, height** : uint32_t
:   

**build**(weights, w, h)
:   Allocate the host arrays with new[] and fill them.

    - **Parameter** `weights` (const float\*): width × height weights, row-major
    - **Parameter** `w, h` (uint32_t): Grid size

**sample**(u, pdf) → [Point2f](math.md#api-Point3)
:   - **Parameter** `u` ([Point2f](math.md#api-Point3)): Uniform sample
    - **Parameter** `pdf` (float&): Density with respect to area in [0, 1)<sup>2</sup> (output)
    - **Returns** → [Point2f](math.md#api-Point3): Sampled point

**pdf**(p) → float
:   - **Parameter** `p` ([Point2f](math.md#api-Point3)): Point in [0, 1)<sup>2</sup>
    - **Returns** → float: Density of sample() choosing p
