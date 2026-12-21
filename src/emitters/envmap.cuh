#pragma once

#include <cstdint>
#include "types.cuh"
#include "frame.cuh"
#include "texture.cuh"
#include "surface_interaction.cuh"
#include "emitter_sample.cuh"

namespace futaba {

// Lat-long environment map at infinity, as in Mitsuba.
// Only the direction matters: every point in the scene sees the same sky.
//
// In the envmap's local frame (y up):
//     phi   = 2 pi u     angle around the y axis, u = 0 looks along -z
//     theta = pi v       angle down from +y, v = 0 is straight up
//     d     = (sin(phi) sin(theta),  cos(theta),  -cos(phi) sin(theta))
struct EnvmapEmitter {
    Color3f  scale;
    Frame    frame;              // local to world, from the envmap's to_world
    int      textureId;
    float    sceneRadius = 0.f;  // set on upload

    HD Point2f directionToUV(const Vector3f& worldDirection) const {
        const Vector3f d = frame.to_local(worldDirection);

        // theta = acos(d.y), written with atan2 to stay accurate near the poles
        const float phi   = atan2f(d.x, -d.z);
        const float theta = atan2f(sqrtf(d.x * d.x + d.z * d.z), d.y);

        float u = phi * INV_TWOPI;
        u -= floorf(u);                  // atan2 gives [-pi, pi]; wrap u into [0, 1)
        const float v = theta * INV_PI;

        return Point2f(u, v);
    }

    HD Vector3f uvToDirection(const Point2f& uv) const {
        const float pi    = (float)M_PI;
        const float phi   = 2.f * pi * uv.x;
        const float theta = pi * uv.y;

        const Vector3f d(sinf(phi) * sinf(theta),
                         cosf(theta),
                         -cosf(phi) * sinf(theta));

        return frame.to_world(d);
    }

    // Converts the image pdf (per du dv) to a pdf per solid angle:
    //     d omega = sin(theta) d theta d phi = 2 pi^2 sin(theta) du dv
    //     pdf(omega) = pdf(u, v) / (2 pi^2 sin(theta))
    HD static float solidAnglePdf(float imagePdf, const Point2f& uv) {
        const float pi       = (float)M_PI;
        const float sinTheta = sinf(pi * uv.y);
        if (sinTheta <= 0.f)
            return 0.f;

        return imagePdf / (2.f * pi * pi * sinTheta);
    }

    HD Color3f radiance(const Point2f& uv, const EmitterContext& ctx) const {
        // Keep v within the first and last row centres so filtering does not wrap across the poles
        const Texture& tex = ctx.textures[textureId];
        const float halfRow = 0.5f / tex.height;
        const float v = clamp(uv.y, halfRow, 1.f - halfRow);
        return scale * evalTexture(tex, ctx.texels, Point2f(uv.x, v));
    }

    // si.wo points back along the ray, so the ray looked towards -si.wo
    HD Color3f eval(const SurfaceInteraction& si, const EmitterContext& ctx) const {
        return radiance(directionToUV(-si.wo), ctx);
    }

    HD float luminance(const EmitterContext& ctx) const {
        return getLuminance(scale * ctx.textures[textureId].mean);
    }

    HD float power(const EmitterContext& ctx) const {
        return 4.f * (float)M_PI * (float)M_PI * sceneRadius * sceneRadius * luminance(ctx);
    }

    // The position does not matter, only the direction
    HD float pdf(const Point3f& /*ref*/, const SurfaceInteraction& lightHit,
                 const EmitterContext& ctx) const {
        const Point2f uv = directionToUV(-lightHit.wo);
        return solidAnglePdf(ctx.envmapDist->pdf(uv), uv);
    }

    // Picks a pixel by brightness. es.p is placed outside the scene's bounding
    // sphere, only so the shadow ray has an end point.
    HD EmitterSample sample(const Point3f& ref, const Point2f& u, const EmitterContext& ctx) const {
        float imagePdf;
        const Point2f uv = ctx.envmapDist->sample(u, imagePdf);

        EmitterSample es;
        es.pdf = solidAnglePdf(imagePdf, uv);
        if (es.pdf <= 0.f)
            return EmitterSample{};

        es.wi    = uvToDirection(uv);
        es.dist  = 2.f * sceneRadius;
        es.p     = ref + es.wi * es.dist;
        es.n     = -es.wi;
        es.value = radiance(uv, ctx);
        return es;
    }
};

} // namespace futaba
