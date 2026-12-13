#pragma once

#include <cstdint>
#include "types.cuh"
#include "triangle.cuh"
#include "surface_interaction.cuh"
#include "emitter_sample.cuh"


namespace futaba{

// Area of triangle t after toWorld
HD float worldArea(const Triangle& t, const Matrix4f& toWorld) {
    const Point3f p0 = toWorld * t.p0;
    const Point3f p1 = toWorld * t.p1;
    const Point3f p2 = toWorld * t.p2;
    return 0.5f * length(cross(p1 - p0, p2 - p0));
}

// Light on instance instanceId. Samples its mesh's triangles uniformly, then a
// uniform point on the chosen triangle, and moves the sample to world space.
struct AreaEmitter{
    Color3f         radiance;
    bool            twoSided;
    uint32_t        instanceId;  // index into Scene::instances
    int             textureId;   // Radiance texture, or -1

    HD Color3f eval(const SurfaceInteraction& si, const EmitterContext& ctx) const {
        if (!twoSided && dot(si.frame.n, si.wo) <= 0.f)
            return Color3f(0.f);
        
        return textureId >= 0 ? evalTexture(ctx.textures[textureId], ctx.texels, si.uv) : radiance;
    }

    // lightHit is already in world space (Scene::intersect moves it)
    HD float pdf(const Point3f& ref, const SurfaceInteraction& lightHit, const EmitterContext& ctx) const {
        Vector3f d = lightHit.p - ref;
        float dist = length(d);
        if (dist <= 0.f)
            return 0.f;

        Vector3f wi = d / dist;
        float cosTheta_y = dot(lightHit.n, -wi);

        if (!twoSided && cosTheta_y <= 0.f)
            return 0.f;
        cosTheta_y = fabsf(cosTheta_y);
        if (cosTheta_y <= 0.f)
            return 0.f;

        const MeshInstance& inst = ctx.instances[instanceId];
        const Mesh& mesh = ctx.meshes[inst.meshId];
        const float area = worldArea(ctx.triangles[lightHit.prim_id], inst.toWorld);
        if (area <= 0.f)
            return 0.f;

        // p(triangle | mesh) * p(point | triangle), converted to solid angle
        return (1.0f / mesh.triangleCount) * (1.0f / area) * (dist * dist / cosTheta_y);
    }

    HD EmitterSample sample(const Point3f& ref, const Point2f& u, const EmitterContext& ctx) const {
        const MeshInstance& inst = ctx.instances[instanceId];
        const Mesh& mesh = ctx.meshes[inst.meshId];
        if (mesh.triangleCount == 0)
            return EmitterSample{};

        // u.x picks the triangle, and its remainder is reused for the point
        uint32_t k = uint32_t(u.x * mesh.triangleCount);
        if (k > mesh.triangleCount - 1) k = mesh.triangleCount - 1;
        const float ux_reused = u.x * mesh.triangleCount - k;
        const Triangle& tri = ctx.triangles[mesh.triangleStart + k];

        const float area = worldArea(tri, inst.toWorld);
        if (area <= 0.f)
            return EmitterSample{};

        // Object space to world space; normals use the inverse transpose of toWorld
        Point2f uv;
        const Point3f  p = inst.toWorld * tri.sampleSurface(Point2f(ux_reused, u.y), uv);
        const Vector3f n = normalize(inst.toObject.transpose() * tri.normal());

        Vector3f d = p - ref;
        float dist = length(d);
        if (dist <= 0.f)
            return EmitterSample{};

        Vector3f wi = d / dist;
        float cosTheta_y = dot(n, -wi);

        if (!twoSided && cosTheta_y <= 0.f)
            return EmitterSample{};
        cosTheta_y = fabsf(cosTheta_y);
        if (cosTheta_y <= 0.f)
            return EmitterSample{};

        // p(triangle | mesh) * p(point | triangle), converted to solid angle
        float pdf = (1.0f / mesh.triangleCount) * (1.0f / area) * (dist * dist / cosTheta_y);
        const Color3f Le = textureId >= 0 ? evalTexture(ctx.textures[textureId], ctx.texels, uv) : radiance;
        return EmitterSample{p, n, wi, dist, pdf, Le};
    }
};

}
