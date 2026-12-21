#include "renderer.h"
#include "frame_params.h"
#include "optix_renderer.h"

namespace futaba {

void renderFrame(const Scene&             scene,
                 const PerspectiveCamera& camera,
                 const RenderSettings&    settings,
                 HDRFilm&                 film,
                 uchar4*                  display)
{
    static unsigned int frame = 0;

    if (!settings.accumulate)
        film.clear();
    film.sampleCount++;

    FrameParams params;
    params.scene                    = scene;
    params.scene.lightSampler.type  = settings.lightSampler;
    params.scene.use_vertex_normals = settings.vertexNormals;
    params.camera                   = camera;
    params.settings                 = settings;
    params.accumulation             = film.d_pixels;
    params.albedoAccumulation       = film.d_albedo;
    params.normalAccumulation       = film.d_normal;
    params.display                  = display;
    params.width                    = film.width;
    params.height                   = film.height;
    params.sampleIndex              = film.sampleCount;
    params.seed                     = ++frame;

    if (scene.optix.handle == 0)
        return;
    launchOptix(params);
}

} // namespace futaba
