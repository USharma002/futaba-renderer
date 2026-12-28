#pragma once

#include "surface_interaction.cuh"
#include "texture.cuh"

namespace futaba {

// The shading frame of the surface moved along its normal by scale times the luminance of heightMap
HD Frame bumpMapFrame(const SurfaceInteraction& si, const Texture& heightMap, float scale) {
    const Texture& t = heightMap;

    // One texel as a step in uv, so the differences below sample neighbouring texels
    const float uRate = sqrtf(Sqr(t.width * t.uvScale.x) + Sqr(t.height * t.uvCross.y));
    const float vRate = sqrtf(Sqr(t.width * t.uvCross.x) + Sqr(t.height * t.uvScale.y));
    const float du = uRate > 0.f ? 1.f / uRate : 1e-3f;
    const float dv = vRate > 0.f ? 1.f / vRate : 1e-3f;

    // Slope of the height map along u and along v, by central differences
    const float dhdu = (getLuminance(evalTexture(t, Point2f(si.uv.x + du, si.uv.y))) -
                        getLuminance(evalTexture(t, Point2f(si.uv.x - du, si.uv.y)))) / (2.f * du);
    const float dhdv = (getLuminance(evalTexture(t, Point2f(si.uv.x, si.uv.y + dv))) -
                        getLuminance(evalTexture(t, Point2f(si.uv.x, si.uv.y - dv)))) / (2.f * dv);

    // Tangents of the bumped surface p' = p + h n, in world space (the h dn/du term dropped)
    const Vector3f n0   = si.frame.n;
    const Vector3f dpdu = si.dpdu + n0 * (scale * dhdu - dot(n0, si.dpdu));
    const Vector3f dpdv = si.dpdv + n0 * (scale * dhdv - dot(n0, si.dpdv));

    // New normal: perpendicular to both tangents, on the same side as n0
    Vector3f n = cross(dpdu, dpdv);
    if (dot(n, n) == 0.f)
        return si.frame;

    n = normalize(n);
    if (dot(n, n0) < 0.f) n = -n;
    return Frame(n, dpdu);
}

} // namespace futaba
