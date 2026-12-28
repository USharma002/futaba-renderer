#pragma once

#include "common.cuh"
#include "ray.cuh"

namespace futaba {

struct AABB {
    Point3f min{infinity()};
    Point3f max{-infinity()};

    // Corner i: 0 = min, 1 = max.
    HD const Point3f& operator[](int i) const { return i == 0 ? min : max; }
    HD Point3f&       operator[](int i)       { return i == 0 ? min : max; }

    void expand(const Point3f &v){
        min.x = fminf(min.x, v.x);
        min.y = fminf(min.y, v.y);
        min.z = fminf(min.z, v.z);

        max.x = fmaxf(max.x, v.x);
        max.y = fmaxf(max.y, v.y);
        max.z = fmaxf(max.z, v.z);
    }

    void expand(const AABB& box) {
        expand(box.min);
        expand(box.max);
    }

    bool isEmpty() const { return min.x > max.x; }

    HD Point3f centroid() const { return (min + max) * 0.5f; }

    float surfaceArea() const {
        Vector3f e = max - min;
        return 2.f * (e.x * e.y + e.y * e.z + e.z * e.x);
    }

    // Box around the eight corners moved by M
    AABB transformed(const Matrix4f& M) const {
        AABB box;
        if (isEmpty())
            return box;
        for (int c = 0; c < 8; ++c)
            box.expand(M * Point3f((*this)[c & 1].x, (*this)[(c >> 1) & 1].y, (*this)[(c >> 2) & 1].z));
        return box;
    }

    // Slab test: does the ray hit the box between ray.mint and ray.maxt?
    HD bool intersect(const Ray& ray, float tMin, float tMax) const {
        for (int a = 0; a < 3; a++) {
            float t0 = (min[a] - ray.o[a]) * ray.dRcp[a];
            float t1 = (max[a] - ray.o[a]) * ray.dRcp[a];
            if (t0 > t1) { float tmp = t0; t0 = t1; t1 = tmp; }   // ray travels towards -axis

            // fmaxf/fminf ignore NaN, which appears when the origin lies exactly
            // on a slab of an axis the ray runs parallel to (0 * inf).
            tMin = fmaxf(tMin, t0);
            tMax = fminf(tMax, t1);
            if (tMin > tMax) return false;
        }
        return true;
    }
};

} // namespace futaba
