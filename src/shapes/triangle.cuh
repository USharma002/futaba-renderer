#pragma once

#include "common.cuh"
#include "ray.cuh"
#include "surface_interaction.cuh"

namespace futaba {

struct Triangle {
    // Vertex positions in the mesh's object space.
    Point3f p0;
    Point3f p1;
    Point3f p2;

    // Vertex normals in object space, valid only if has_normals.
    Vector3f n0;
    Vector3f n1;
    Vector3f n2;

    bool     has_normals = false;

    // Texture coordinates, valid only if has_uvs.
    Point2f  uv0;
    Point2f  uv1;
    Point2f  uv2;

    bool     has_uvs = false;

    // Möller–Trumbore. On a hit within [t_min, t_max], fills `rec` and returns true.
    HD bool intersect(const Ray& r, float t_min, float t_max, SurfaceInteraction& rec,
                      bool use_vertex_normals) const {
        const Vector3f edge1 = p1 - p0;
        const Vector3f edge2 = p2 - p0;
        const Vector3f pvec  = cross(r.d, edge2);

        // Near zero: the ray is parallel to the triangle's plane.
        const float det = dot(edge1, pvec);
        if (det > -1e-8f && det < 1e-8f)
            return false;
        const float invDet = 1.0f / det;

        // Barycentric coordinates: u for p1, v for p2, 1 - u - v for p0.
        const Vector3f tvec = r.o - p0;
        const float u = dot(tvec, pvec) * invDet;
        if (u < 0.0f || u > 1.0f)
            return false;

        const Vector3f qvec = cross(tvec, edge1);
        const float v = dot(r.d, qvec) * invDet;
        if (v < 0.0f || u + v > 1.0f)
            return false;

        const float t = dot(edge2, qvec) * invDet;
        if (t < t_min || t > t_max)
            return false;

        fillHit(r, t, u, v, rec, use_vertex_normals);
        return true;
    }

    // Fills `rec` for a hit at distance t with barycentrics u (p1) and v (p2).
    HD void fillHit(const Ray& r, float t, float u, float v, SurfaceInteraction& rec,
                    bool use_vertex_normals) const {
        rec.t  = t;
        rec.p  = r(t);
        rec.wo = -r.d;
        rec.n  = normal();

        // Barycentric weight of p0
        const float w = 1.0f - u - v;

        // Interpolated vertex normal if available and enabled, otherwise the geometric normal
        const Vector3f shadingN = (has_normals && use_vertex_normals)
            ? normalize(n0 * w + n1 * u + n2 * v)
            : rec.n;

        // Without texture coordinates, uv is the barycentric (u, v) and the tangent is arbitrary.
        if (has_uvs) {
            rec.uv    = Point2f(uv0.x * w + uv1.x * u + uv2.x * v,
                                uv0.y * w + uv1.y * u + uv2.y * v);
            uvDerivatives(rec.dpdu, rec.dpdv);
            rec.frame = Frame(shadingN, rec.dpdu);
        } else {
            rec.uv    = Point2f(u, v);
            rec.frame = Frame(shadingN);
        }
    }

    // How the position changes along u and along v on this triangle.
    // Solves edge1 = dU1 * dpdu + dV1 * dpdv and edge2 = dU2 * dpdu + dV2 * dpdv;
    // both are zero if the uvs are degenerate.
    HD void uvDerivatives(Vector3f& dpdu, Vector3f& dpdv) const {
        const Vector3f edge1 = p1 - p0;
        const Vector3f edge2 = p2 - p0;

        const float dU1 = uv1.x - uv0.x;
        const float dV1 = uv1.y - uv0.y;
        const float dU2 = uv2.x - uv0.x;
        const float dV2 = uv2.y - uv0.y;

        const float det = dU1 * dV2 - dU2 * dV1;
        if (fabsf(det) < 1e-12f) {
            dpdu = Vector3f(0.f);
            dpdv = Vector3f(0.f);
            return;
        }

        const float invDet = 1.f / det;
        dpdu = ( dV2 * edge1 - dV1 * edge2) * invDet;
        dpdv = (-dU2 * edge1 + dU1 * edge2) * invDet;
    }

    HD Point3f centroid() const {
        return (p0 + p1 + p2) / 3.0f;
    }

    // Surface area in object space
    HD float area() const {
        return 0.5f * length(cross(p1 - p0, p2 - p0));
    }

    // Surface area after toWorld
    HD float area(const Matrix4f& toWorld) const {
        const Point3f w0 = toWorld * p0;
        const Point3f w1 = toWorld * p1;
        const Point3f w2 = toWorld * p2;
        return 0.5f * length(cross(w1 - w0, w2 - w0));
    }

    // Geometric normal (unit length, follows the winding p0 -> p1 -> p2)
    HD Normal3f normal() const {
        return normalize(cross(p1 - p0, p2 - p0));
    }

    // Uniformly sample a position on the triangle
    HD Point3f sampleSurface(const Point2f& s) const {
        Point2f uv;
        return sampleSurface(s, uv);
    }

    // Same point, and its uv as fillHit computes it (the barycentrics without texture coordinates)
    HD Point3f sampleSurface(const Point2f& s, Point2f& uv) const {
        // Square to triangle: the square root keeps the points uniform over the area
        const float sqrtX = sqrtf(s.x);
        const float b0 = 1.f - sqrtX;
        const float b1 = s.y * sqrtX;
        const float b2 = 1.f - b0 - b1;

        uv = has_uvs ? Point2f(uv0.x * b0 + uv1.x * b1 + uv2.x * b2,
                               uv0.y * b0 + uv1.y * b1 + uv2.y * b2)
                     : Point2f(b1, b2);

        return p0 * b0 + p1 * b1 + p2 * b2;
    }

    // Area density of sampleSurface()
    HD float pdfSurface() const {
        return 1.f / area();
    }
};

} // namespace futaba
