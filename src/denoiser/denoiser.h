#pragma once

#include <optix.h>
#include <vector_types.h>
#include "hdrfilm.cuh"
#include "tonemap.cuh"

namespace futaba {

// OptiX AI denoiser (HDR model), guided by the first hit's albedo and normal
class Denoiser {
public:
    Denoiser() = default;
    ~Denoiser();

    Denoiser(const Denoiser&)            = delete;
    Denoiser& operator=(const Denoiser&) = delete;

    // Denoises the film's average and writes it, tonemapped, to display
    void denoise(const HDRFilm& film, TonemapType tonemap, uchar4* display);

    // The last denoised image as average radiance, for saving
    Bitmap* toBitmap(const HDRFilm& film) const;

private:
    void resize(int width, int height);
    void release();

    OptixDenoiser m_denoiser    = nullptr;
    CUdeviceptr   m_state       = 0;
    CUdeviceptr   m_scratch     = 0;
    CUdeviceptr   m_intensity   = 0;
    size_t        m_stateSize   = 0;
    size_t        m_scratchSize = 0;
    Color3f*      m_output      = nullptr;
    Color3f*      m_albedo      = nullptr;   // the film's guide sums, averaged
    Color3f*      m_normal      = nullptr;
    int           m_width       = 0;
    int           m_height      = 0;
};

} // namespace futaba
