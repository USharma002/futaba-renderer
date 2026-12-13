#pragma once

#include "frame.cuh"
#include "ray.cuh"
#include "types.cuh"

namespace futaba {

struct TraversalStats { 
    int nodeVisits = 0; 
    int triTests = 0; 
};

struct SurfaceInteraction {
    // World-space geometry
    float    t;
    Point3f  p;
    Normal3f n;          // geometric normal: the actual surface orientation

    // Incoming world-space direction
    Vector3f wo;

    // Surface IDs
    Point2f  uv;
    int      shape_id;
    int      prim_id;
    int      material_id;

    // Shading frame. frame.n is the shading normal (interpolated from the
    // vertex normals), used for lighting; it equals n on flat-shaded meshes.
    Frame frame;

    // Surface derivatives along the texture u and v (zero without UVs)
    Vector3f dpdu;
    Vector3f dpdv;

    HD SurfaceInteraction()
        : t(infinity()), p(0.f), n(0.f),
          shape_id(-1), prim_id(-1), material_id(-1), frame(), dpdu(0.f), dpdv(0.f) {}

    HD bool is_valid() const { return isfinite(t); }

    HD Vector3f to_world(const Vector3f& v) const { return frame.to_world(v); }
    HD Vector3f to_local(const Vector3f& v) const { return frame.to_local(v); }

    // Spawn an offset ray to avoid self-intersection.
    HD Ray3f spawn_ray(const Vector3f& d) const {
        const float sign = (dot(d, n) >= 0.f) ? 1.f : -1.f;
        const float eps    = 8.9e-5f * (1.f + fmaxf(fabsf(p.x), fmaxf(fabsf(p.y), fabsf(p.z))));
        const Vector3f off = Vector3f(n.x, n.y, n.z) * (eps * sign);
        return Ray3f(p + off, d, 0.f, infinity());
    }
};

} // namespace futaba
