#include "denoiser.h"
#include <optix_stubs.h>
#include "bitmap.h"
#include "optix_context.h"
#include "cuda_check.h"

#include <algorithm>

namespace futaba {

namespace {

__global__ void toDisplay(const Color3f* image, int count, float invSamples, TonemapType tonemap, uchar4* display) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < count)
        display[i] = toDisplayPixel(image[i] * invSamples, tonemap);
}

__global__ void average(const Color3f* sums, int count, float invSamples, Color3f* averages) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < count)
        averages[i] = sums[i] * invSamples;
}

OptixImage2D image(const Color3f* pixels, int width, int height) {
    OptixImage2D img = {};
    img.data               = (CUdeviceptr)pixels;
    img.width              = (unsigned int)width;
    img.height             = (unsigned int)height;
    img.rowStrideInBytes   = (unsigned int)(width * sizeof(Color3f));
    img.pixelStrideInBytes = (unsigned int)sizeof(Color3f);
    img.format             = OPTIX_PIXEL_FORMAT_FLOAT3;
    return img;
}

} // namespace

Denoiser::~Denoiser() {
    release();
}

void Denoiser::release() {
    if (m_denoiser) optixDenoiserDestroy(m_denoiser);
    cudaFree((void*)m_state);
    cudaFree((void*)m_scratch);
    cudaFree((void*)m_intensity);
    cudaFree(m_output);
    cudaFree(m_albedo);
    cudaFree(m_normal);
    m_denoiser = nullptr;
    m_state = m_scratch = m_intensity = 0;
    m_output = m_albedo = m_normal = nullptr;
    m_width = m_height = 0;
}

void Denoiser::resize(int width, int height) {
    release();

    OptixDenoiserOptions options = {};
    options.guideAlbedo = 1;
    options.guideNormal = 1;
    OPTIX_CHECK(optixDenoiserCreate(optixContext(), OPTIX_DENOISER_MODEL_KIND_HDR, &options, &m_denoiser));

    OptixDenoiserSizes sizes = {};
    OPTIX_CHECK(optixDenoiserComputeMemoryResources(m_denoiser, width, height, &sizes));
    m_stateSize   = sizes.stateSizeInBytes;
    m_scratchSize = std::max(sizes.withoutOverlapScratchSizeInBytes, sizes.computeIntensitySizeInBytes);

    CUDA_CHECK(cudaMalloc((void**)&m_state,     m_stateSize));
    CUDA_CHECK(cudaMalloc((void**)&m_scratch,   m_scratchSize));
    CUDA_CHECK(cudaMalloc((void**)&m_intensity, sizeof(float)));
    CUDA_CHECK(cudaMalloc((void**)&m_output,    (size_t)width * height * sizeof(Color3f)));
    CUDA_CHECK(cudaMalloc((void**)&m_albedo,    (size_t)width * height * sizeof(Color3f)));
    CUDA_CHECK(cudaMalloc((void**)&m_normal,    (size_t)width * height * sizeof(Color3f)));

    OPTIX_CHECK(optixDenoiserSetup(m_denoiser, 0, width, height, m_state, m_stateSize, m_scratch, m_scratchSize));
    m_width  = width;
    m_height = height;
}

void Denoiser::denoise(const HDRFilm& film, TonemapType tonemap, uchar4* display) {
    if (film.sampleCount == 0)
        return;
    if (film.width != m_width || film.height != m_height)
        resize(film.width, film.height);

    // The film holds sums; the denoiser keeps the input's scale
    OptixDenoiserLayer layer = {};
    layer.input  = image(film.d_pixels, film.width, film.height);
    layer.output = image(m_output, film.width, film.height);

    OPTIX_CHECK(optixDenoiserComputeIntensity(m_denoiser, 0, &layer.input, m_intensity, m_scratch, m_scratchSize));

    OptixDenoiserParams params = {};
    params.hdrIntensity = m_intensity;

    const int count = film.width * film.height;
    const float invSamples = 1.f / (float)film.sampleCount;
    average<<<(count + 255) / 256, 256>>>(film.d_albedo, count, invSamples, m_albedo);
    average<<<(count + 255) / 256, 256>>>(film.d_normal, count, invSamples, m_normal);
    CUDA_CHECK(cudaGetLastError());

    OptixDenoiserGuideLayer guide = {};
    guide.albedo = image(m_albedo, film.width, film.height);
    guide.normal = image(m_normal, film.width, film.height);
    OPTIX_CHECK(optixDenoiserInvoke(m_denoiser, 0, &params, m_state, m_stateSize, &guide, &layer, 1, 0, 0,
                                    m_scratch, m_scratchSize));

    toDisplay<<<(count + 255) / 256, 256>>>(m_output, count, invSamples, tonemap, display);
    CUDA_CHECK(cudaGetLastError());
}

Bitmap* Denoiser::toBitmap(const HDRFilm& film) const {
    Bitmap* bitmap = new Bitmap(m_width, m_height);
    CUDA_CHECK(cudaMemcpy(bitmap->pixels.data(), m_output, (size_t)m_width * m_height * sizeof(Color3f),
                          cudaMemcpyDeviceToHost));

    const float invSamples = 1.f / (float)film.sampleCount;
    for (Color3f& pixel : bitmap->pixels)
        pixel *= invSamples;
    return bitmap;
}

} // namespace futaba
