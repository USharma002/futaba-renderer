#pragma once

#include <cstdint>
#include "types.cuh"

namespace futaba {

// Discrete probability distribution over count entries, sampled by inverting its CDF.
struct DiscreteDistribution1D {
    float*   cdf   = nullptr;
    uint32_t count = 0;
    float    sum   = 0.f;

    /// Build the normalized CDF (count + 1 entries) from n non-negative weights
    void build(const float* weights, uint32_t n) {
        count = n;
        
        // Will need to delete this in scene.release() !
        cdf = new float[n + 1];
        cdf[0] = 0.f;
        
        for (uint32_t i = 1; i <= n; ++i){
            cdf[i] = cdf[i - 1] + weights[i - 1];
        }

        sum = cdf[n];
        if (sum <= 0.f) {
            count = 0;
            return;
        }

        for (uint32_t i = 1; i <= n; ++i) cdf[i] /= sum;
        cdf[n] = 1.f;
    }

    // Probability of choosing entry i [ p(x = i) ]
    HD float pmf(uint32_t i) const { 
        if (i >= count) return 0.f;
        return cdf[i + 1] - cdf[i];
    }

    // Sample an entry index and return its probability in pmf
    HD uint32_t sample(float u, float& pmf) const {
        uint32_t lo = 0, hi = count;
        while (lo < hi) {
            uint32_t mid = (lo + hi) / 2;
            if (cdf[mid + 1] <= u) lo = mid + 1;
            else                   hi = mid;
        }
        
        uint32_t i = lo < count ? lo : count - 1;

        pmf = cdf[i + 1] - cdf[i];
        return i;
    }
};


// Fills cdf (n + 1 entries) from n weights and returns their sum; uniform if the sum is 0
inline float buildCDF(const float* weights, uint32_t n, float* cdf) {
    cdf[0] = 0.f;
    for (uint32_t i = 1; i <= n; ++i)
        cdf[i] = cdf[i - 1] + weights[i - 1];
    const float sum = cdf[n];
    for (uint32_t i = 1; i <= n; ++i)
        cdf[i] = sum > 0.f ? cdf[i] / sum : (float)i / n;
    cdf[n] = 1.f;
    return sum;
}

// Index of the entry of a normalized CDF (n + 1 entries) that contains u, and its probability
HD uint32_t sampleCDF(const float* cdf, uint32_t n, float u, float& pmf) {
    uint32_t lo = 0, hi = n;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2;
        if (cdf[mid + 1] <= u) lo = mid + 1;
        else                   hi = mid;
    }
    const uint32_t i = lo < n ? lo : n - 1;
    pmf = cdf[i + 1] - cdf[i];
    return i;
}

// Piecewise-constant density over [0,1)^2 from a row-major grid of width * height weights.
// x runs along a row, y across rows (row 0 at y = 0).
struct DiscreteDistribution2D {
    float*   marginal    = nullptr;   // height + 1, over rows
    float*   conditional = nullptr;   // height * (width + 1), row r starts at r * (width + 1)
    uint32_t width = 0, height = 0;

    void build(const float* weights, uint32_t w, uint32_t h) {
        width  = w;
        height = h;
        marginal    = new float[h + 1];
        conditional = new float[h * (w + 1)];

        float* rowSums = new float[h];
        for (uint32_t r = 0; r < h; ++r)
            rowSums[r] = buildCDF(weights + r * w, w, conditional + r * (w + 1));
        buildCDF(rowSums, h, marginal);
        delete[] rowSums;
    }

    // Point in [0,1)^2 and its density with respect to area in [0,1)^2
    HD Point2f sample(const Point2f& u, float& pdf) const {
        float pmfRow, pmfCol;
        const uint32_t r   = sampleCDF(marginal, height, u.y, pmfRow);
        const float*   row = conditional + r * (width + 1);
        const uint32_t c   = sampleCDF(row, width, u.x, pmfCol);

        const float dy = fminf((u.y - marginal[r]) / pmfRow, 0x1.fffffep-1f);
        const float dx = fminf((u.x - row[c]) / pmfCol, 0x1.fffffep-1f);

        pdf = pmfRow * pmfCol * (float)(width * height);
        return Point2f((c + dx) / width, (r + dy) / height);
    }

    HD float pdf(const Point2f& p) const {
        uint32_t c = (uint32_t)fmaxf(p.x * width, 0.f);
        uint32_t r = (uint32_t)fmaxf(p.y * height, 0.f);
        if (c >= width)  c = width - 1;
        if (r >= height) r = height - 1;
        const float* row = conditional + r * (width + 1);
        return (marginal[r + 1] - marginal[r]) * (row[c + 1] - row[c]) * (float)(width * height);
    }
};

} // namespace futaba
