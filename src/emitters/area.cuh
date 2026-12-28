#pragma once

#include <cstdint>
#include "types.cuh"
#include "triangle.cuh"
#include "surface_interaction.cuh"
#include "emitter_sample.cuh"
#include "light_bvh.cuh"


namespace futaba{

// Light on instance instanceId. Samples its mesh's triangles uniformly unless the light sampler
// chose one, then a uniform point on that triangle, and moves the sample to world space.
struct AreaEmitter{
    Color3f         radiance;
    bool            twoSided;
    uint32_t        instanceId;  // index into Scene::instances
    int             textureId;   // Radiance texture, or -1

    HD Color3f eval(const SurfaceInteraction& si, const EmitterContext& ctx) const {
        if (!twoSided && dot(si.n, si.wo) <= 0.f)
            return Color3f(0.f);
        
        return textureId >= 0 ? evalTexture(ctx.textures[textureId], si.uv) : radiance;
    }

    HD float luminance(const EmitterContext& /*ctx*/) const {
        return getLuminance(radiance);
    }

    HD float power(const EmitterContext& ctx) const {
        const MeshInstance& inst = ctx.instances[instanceId];
        const float worldArea = inst.area(ctx.buffers, ctx.meshes[inst.meshId]);
        return (twoSided ? 2.f : 1.f) * (float)M_PI * worldArea * luminance(ctx);
    }

    // lightHit is already in world space (Scene::intersect moves it)
    HD float pdf(const Point3f& ref, const SurfaceInteraction& lightHit, const EmitterContext& ctx,
                 bool triangleChosen) const {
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
        const float area = mesh.triangle(ctx.buffers, lightHit.prim_id).area(inst.toWorld);
        if (area <= 0.f)
            return 0.f;

        // p(triangle | mesh) * p(point | triangle), converted to solid angle
        const float trianglePmf = triangleChosen ? 1.f : 1.f / mesh.faceCount;
        return trianglePmf * (1.0f / area) * (dist * dist / cosTheta_y);
    }

    // triangleId is the triangle the light sampler chose, or -1
    HD EmitterSample sample(const Point3f& ref, const Point2f& u, const EmitterContext& ctx, int triangleId) const {
        const MeshInstance& inst = ctx.instances[instanceId];
        const Mesh& mesh = ctx.meshes[inst.meshId];
        if (mesh.faceCount == 0)
            return EmitterSample{};

        uint32_t face        = (uint32_t)triangleId;
        float    trianglePmf = 1.f;
        float    ux_reused   = u.x;

        if (triangleId < 0) {
            // u.x picks the triangle, and its remainder is reused for the point
            uint32_t k = uint32_t(u.x * mesh.faceCount);
            if (k > mesh.faceCount - 1) k = mesh.faceCount - 1;
            face        = mesh.faceOffset + k;
            trianglePmf = 1.f / mesh.faceCount;
            ux_reused   = u.x * mesh.faceCount - k;
        }

        const Triangle tri = mesh.triangle(ctx.buffers, face);

        const float area = tri.area(inst.toWorld);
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
        float pdf = trianglePmf * (1.0f / area) * (dist * dist / cosTheta_y);
        const Color3f Le = textureId >= 0 ? evalTexture(ctx.textures[textureId], uv) : radiance;
        return EmitterSample{p, wi, dist, pdf, Le};
    }

    // One triangle of the light, for the light BVH; no power if it has no area
    LightBounds bounds(int triangleId, const EmitterContext& ctx) const {
        const MeshInstance& inst = ctx.instances[instanceId];
        const Triangle tri  = ctx.meshes[inst.meshId].triangle(ctx.buffers, triangleId);
        const float    area = tri.area(inst.toWorld);

        LightBounds lb;
        if (area <= 0.f)
            return lb;

        lb.box.expand(inst.toWorld * tri.p0);
        lb.box.expand(inst.toWorld * tri.p1);
        lb.box.expand(inst.toWorld * tri.p2);
        lb.power      = area * luminance(ctx);
        lb.normalCone = DirectionCone(inst.toObject.transpose() * tri.normal(), 1.f);
        lb.cosTheta_e = 0.f;
        lb.twoSided   = twoSided;
        lb.triangleId = triangleId;
        return lb;
    }
};

}
