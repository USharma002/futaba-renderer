#include "offline.h"

#include <chrono>
#include <cstdio>
#include <memory>
#include <cuda_runtime.h>

#include "bitmap.h"
#include "hdrfilm.cuh"
#include "perspective.cuh"
#include "renderer.h"
#include "scene.cuh"
#include "scene_loader.h"

namespace futaba {

namespace {

constexpr int kDefaultSpp      = 64;
constexpr int kUnlimitedDepth  = 1024;

// Mitsuba / Nori integrator names to ours
bool integratorFromName(const std::string& name, IntegratorType& type) {
    auto starts = [&](const char* prefix) { return name.rfind(prefix, 0) == 0; };
    if (name.empty() || starts("path"))  type = IntegratorType::Path;
    else if (starts("volpath"))          type = IntegratorType::VolPath;
    else if (name == "normals")          type = IntegratorType::Normals;
    else if (name == "ao")               type = IntegratorType::AO;
    else if (name == "albedo")           type = IntegratorType::Albedo;
    else if (name == "depth")            type = IntegratorType::Depth;
    else if (name == "phong")            type = IntegratorType::Phong;
    else if (name == "primitives")       type = IntegratorType::Primitives;
    else if (name == "heatmap")          type = IntegratorType::Heatmap;
    else return false;
    return true;
}

bool lightSamplerFromName(const std::string& name, LightSamplerType& type) {
    if (name.empty() || name == "power") type = LightSamplerType::Power;
    else if (name == "uniform")          type = LightSamplerType::Uniform;
    else if (name == "bvh")              type = LightSamplerType::BVH;
    else return false;
    return true;
}

double secondsSince(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

// Rewrites one line, short enough not to wrap in narrow terminals:
//   [########------------]  42%  1720/4096 spp  9:58, 13:46 left
void printProgress(int samplesDone, int samplesTotal, double elapsedSeconds) {
    constexpr int kBarWidth = 20;
    const int filled = samplesDone * kBarWidth / samplesTotal;
    const int percent = samplesDone * 100 / samplesTotal;
    const int secondsLeft = (int)(elapsedSeconds / samplesDone * (samplesTotal - samplesDone));
    const int secondsElapsed = (int)elapsedSeconds;

    std::string bar(kBarWidth, '-');
    for (int i = 0; i < filled; ++i)
        bar[i] = '#';

    printf("\r  [%s] %3d%%  %d/%d spp  %d:%02d, %d:%02d left ",
           bar.c_str(), percent, samplesDone, samplesTotal,
           secondsElapsed / 60, secondsElapsed % 60, secondsLeft / 60, secondsLeft % 60);
    fflush(stdout);
}

} // namespace

bool renderOffline(const OfflineOptions& options) {
    RenderSettings settings;
    if (!lightSamplerFromName(options.lightSampler, settings.lightSampler)) {
        fprintf(stderr, "Unknown light sampler '%s'.\n", options.lightSampler.c_str());
        return false;
    }

    LoadedScene loaded;
    std::string error;

    const auto loadStart = std::chrono::steady_clock::now();
    if (!loadScene(options.scenePath, loaded, error)) {
        fprintf(stderr, "Scene load failed: %s\n", error.c_str());
        return false;
    }
    printSceneInfo(loaded, options.scenePath, secondsSince(loadStart) * 1000.0, settings.lightSampler);

    if (!loaded.hasCamera) {
        fprintf(stderr, "The scene has no camera, nothing to render.\n");
        return false;
    }

    const std::string integratorName = !options.integrator.empty() ? options.integrator : loaded.integrator;
    settings.vertexNormals = true;
    if (!integratorFromName(integratorName, settings.integrator)) {
        fprintf(stderr, "Unknown integrator '%s'.\n", integratorName.c_str());
        return false;
    }

    const int spp = options.spp > 0 ? options.spp : (loaded.sampleCount > 0 ? loaded.sampleCount : kDefaultSpp);
    int depth = options.maxDepth != 0 ? options.maxDepth : (loaded.maxDepth != 0 ? loaded.maxDepth : -1);
    if (depth < 0) depth = kUnlimitedDepth;
    settings.maxDepth = depth;
    if (loaded.rrDepth > 0) settings.rrDepth = loaded.rrDepth;

    const int width  = options.width  > 0 ? options.width  : loaded.filmWidth;
    const int height = options.height > 0 ? options.height : loaded.filmHeight;

    Scene scene;
    loaded.upload(scene);

    PerspectiveCamera camera(loaded.camOrigin, loaded.camTarget, loaded.camUp, loaded.camFov,
                             (float)width / (float)height);
    camera.setAperture(loaded.camAperture);
    camera.setFocusDistance(loaded.camFocusDistance);

    HDRFilm film(width, height);

    printf("\nRendering %dx%d, %d spp, max depth %s\n", width, height, spp,
           depth == kUnlimitedDepth ? "unlimited" : std::to_string(depth).c_str());

    const auto renderStart = std::chrono::steady_clock::now();
    int lastPercent = -1;
    for (int i = 0; i < spp; ++i) {
        renderFrame(scene, camera, settings, film, nullptr);
        const int percent = (i + 1) * 100 / spp;
        if (percent != lastPercent) {
            cudaDeviceSynchronize();
            printProgress(i + 1, spp, secondsSince(renderStart));
            lastPercent = percent;
        }
    }
    cudaDeviceSynchronize();
    const double renderSeconds = secondsSince(renderStart);

    const cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess) {
        fprintf(stderr, "\nCUDA error: %s\n", cudaGetErrorString(err));
        scene.clear();
        return false;
    }
    printf("\n  done in %.2f s (%.1f ms per spp)\n", renderSeconds, renderSeconds * 1000.0 / spp);

    std::unique_ptr<Bitmap> image(film.toBitmap());
    const bool saved = image->saveEXR(options.outputPath);
    if (saved)
        printf("Saved %s\n", options.outputPath.c_str());

    scene.clear();
    return saved;
}

} // namespace futaba
