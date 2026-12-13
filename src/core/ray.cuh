#pragma once

#include "common.cuh"
#include "types.cuh"
#include <cmath>

namespace futaba {

// A ray segment o + t * d for t in [mint, maxt].
struct Ray3f {
    Point3f  o;
    Vector3f d;
    Vector3f dRcp;   // 1 / d per component, for ray-box tests
    float    mint;
    float    maxt;

    HD Ray3f() : mint(Epsilon), maxt(infinity()) {}

    HD Ray3f(const Point3f& o, const Vector3f& d)
        : o(o), d(d), mint(Epsilon), maxt(infinity()) {
        update();
    }

    HD Ray3f(const Point3f& o, const Vector3f& d, float mint, float maxt)
        : o(o), d(d), mint(mint), maxt(maxt) {
        update();
    }

    // Same ray, different segment.
    HD Ray3f(const Ray3f& ray, float mint, float maxt)
        : o(ray.o), d(ray.d), dRcp(ray.dRcp), mint(mint), maxt(maxt) {}

    // Call after changing d.
    HD void update() { dRcp = Vector3f(1.0f / d.x, 1.0f / d.y, 1.0f / d.z); }

    HD Point3f operator()(float t) const { return o + d * t; }

    HD Ray3f reverse() const {
        Ray3f r(*this);
        r.d    = -d;
        r.dRcp = -dRcp;
        return r;
    }
};

using Ray = Ray3f;

} // namespace futaba
