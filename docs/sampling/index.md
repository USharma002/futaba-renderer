# Sampling

## Description

Path tracing estimates integrals with random samples. A sampler gives uniform random numbers, and warps and discrete distributions turn them into directions, points and choices that favour the important ones.

## Pages

| Page | Summary |
|---|---|
| [Random numbers](random.md) | An independent random stream per pixel and frame |
| [Warps](warps.md) | Map the unit square to disks, spheres and microfacet normals |
| [Discrete distributions](distributions.md) | Pick an entry or a grid cell in proportion to its weight |

## Files

- `src/sampler/sampler.cuh`
- `src/sampler/warp.cuh`
- `src/sampler/distribution.cuh`

## API

[`Sampler`](../api/sampling.md#api-Sampler), [`pcg32`](../api/sampling.md#api-pcg32), [`mixBits`](../api/sampling.md#api-mixBits), [`Warp`](../api/sampling.md#api-Warp), [`DiscreteDistribution1D`](../api/sampling.md#api-DiscreteDistribution1D), [`buildCDF`](../api/sampling.md#api-buildCDF), [`sampleCDF`](../api/sampling.md#api-sampleCDF), [`DiscreteDistribution2D`](../api/sampling.md#api-DiscreteDistribution2D).

All entries: [Sampling API](../api/sampling.md).
