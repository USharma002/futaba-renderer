# Sampling

## Description

Each pixel and frame gets an independent PCG32 random stream. `Warp` maps uniform samples to the distributions used by BSDFs and lights; `DiscreteDistribution1D` picks emitters by inverting a CDF. `DiscreteDistribution2D` samples a piecewise-constant density over [0, 1)<sup>2</sup>: a marginal CDF picks a row, that row's conditional CDF picks a column, so \(p(x, y) = p_\text{row}\,p_\text{col}\,W H\). It is used to importance-sample the environment map.

## Files

- `src/sampler/sampler.cuh`
- `src/sampler/warp.cuh`
- `src/sampler/distribution.cuh`

## API

[`Sampler`](../api/sampling.md#api-Sampler), [`pcg32`](../api/sampling.md#api-pcg32), [`mixBits`](../api/sampling.md#api-mixBits), [`Warp`](../api/sampling.md#api-Warp), [`DiscreteDistribution1D`](../api/sampling.md#api-DiscreteDistribution1D), [`buildCDF`](../api/sampling.md#api-buildCDF), [`sampleCDF`](../api/sampling.md#api-sampleCDF), [`DiscreteDistribution2D`](../api/sampling.md#api-DiscreteDistribution2D). All entries: [Sampling API](../api/sampling.md).
