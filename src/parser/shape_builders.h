#pragma once

#include <cmath>
#include <string>
#include <utility>
#include "frame.cuh"
#include "obj_loader.h"
#include "proplist.h"

namespace futaba {

// Mitsuba's built-in shapes as triangle meshes in object space, with UVs and normals.

inline void addVertex(OBJMesh& m, const Point3f& p, const Vector3f& n, const Point2f& uv) {
    m.positions.push_back(p);
    m.normals.push_back(n);
    m.texcoords.push_back(uv);
}

inline void addTriangle(OBJMesh& m, int a, int b, int c) {
    for (int i : { a, b, c }) {
        m.vertexIndex.push_back(i);
        m.normalIndex.push_back(i);
        m.texcoordIndex.push_back(i);
    }
}

/// [-1, 1]^2 in the xy plane, facing +z
inline OBJMesh makeRectangle() {
    OBJMesh m;
    const Vector3f n(0.f, 0.f, 1.f);
    addVertex(m, Point3f(-1.f, -1.f, 0.f), n, Point2f(0.f, 0.f));
    addVertex(m, Point3f( 1.f, -1.f, 0.f), n, Point2f(1.f, 0.f));
    addVertex(m, Point3f( 1.f,  1.f, 0.f), n, Point2f(1.f, 1.f));
    addVertex(m, Point3f(-1.f,  1.f, 0.f), n, Point2f(0.f, 1.f));
    addTriangle(m, 0, 1, 2);
    addTriangle(m, 2, 3, 0);
    return m;
}

/// [-1, 1]^3, normals pointing out
inline OBJMesh makeCube() {
    OBJMesh m;
    for (int axis = 0; axis < 3; ++axis) {
        for (float sign : { -1.f, 1.f }) {
            Vector3f n(0.f), u(0.f), v(0.f);
            n[axis]           = sign;
            u[(axis + 1) % 3] = 1.f;
            v[(axis + 2) % 3] = 1.f;
            if (sign < 0.f) std::swap(u, v);

            const int base = (int)m.positions.size();
            const Point2f corners[4] = { { 0.f, 0.f }, { 1.f, 0.f }, { 1.f, 1.f }, { 0.f, 1.f } };
            for (const Point2f& c : corners) {
                const Vector3f p = n + u * (2.f * c.x - 1.f) + v * (2.f * c.y - 1.f);
                addVertex(m, Point3f(p.x, p.y, p.z), n, c);
            }
            addTriangle(m, base, base + 1, base + 2);
            addTriangle(m, base + 2, base + 3, base);
        }
    }
    return m;
}

/// Sphere with uv = (phi / 2pi, theta / pi), theta measured from +z
inline OBJMesh makeSphere(const Point3f& center, float radius, int rings = 64, int segments = 128) {
    OBJMesh m;
    for (int i = 0; i <= rings; ++i) {
        const float v     = (float)i / rings;
        const float theta = v * (float)M_PI;
        for (int j = 0; j <= segments; ++j) {
            const float u   = (float)j / segments;
            const float phi = u * 2.f * (float)M_PI;
            const Vector3f n(sinf(theta) * cosf(phi), sinf(theta) * sinf(phi), cosf(theta));
            addVertex(m, center + n * radius, n, Point2f(u, v));
        }
    }
    const int row = segments + 1;
    for (int i = 0; i < rings; ++i) {
        for (int j = 0; j < segments; ++j) {
            const int a = i * row + j, b = a + 1, c = a + row, d = c + 1;
            if (i != 0)         addTriangle(m, a, c, b);
            if (i != rings - 1) addTriangle(m, b, c, d);
        }
    }
    return m;
}

/// Unit disk in the xy plane facing +z, uv = (r, phi / 2pi)
inline OBJMesh makeDisk(int segments = 128) {
    OBJMesh m;
    const Vector3f n(0.f, 0.f, 1.f);
    for (int j = 0; j <= segments; ++j) {
        const float v   = (float)j / segments;
        const float phi = v * 2.f * (float)M_PI;
        addVertex(m, Point3f(0.f, 0.f, 0.f), n, Point2f(0.f, v));
        addVertex(m, Point3f(cosf(phi), sinf(phi), 0.f), n, Point2f(1.f, v));
    }
    for (int j = 0; j < segments; ++j)
        addTriangle(m, 2 * j, 2 * j + 1, 2 * j + 3);
    return m;
}

/// Open cylinder of the given radius from p0 to p1, uv = (phi / 2pi, height fraction)
inline OBJMesh makeCylinder(const Point3f& p0, const Point3f& p1, float radius, int segments = 128) {
    OBJMesh m;
    const Vector3f axis = p1 - p0;
    const Frame frame(normalize(axis));
    for (int j = 0; j <= segments; ++j) {
        const float u   = (float)j / segments;
        const float phi = u * 2.f * (float)M_PI;
        const Vector3f n = frame.s * cosf(phi) + frame.t * sinf(phi);
        addVertex(m, p0 + n * radius,        n, Point2f(u, 0.f));
        addVertex(m, p0 + axis + n * radius, n, Point2f(u, 1.f));
    }
    for (int j = 0; j < segments; ++j) {
        const int a = 2 * j, b = a + 1, c = a + 2, d = a + 3;
        addTriangle(m, a, c, b);
        addTriangle(m, b, c, d);
    }
    return m;
}

inline bool isBuiltinShape(const std::string& type) {
    return type == "rectangle" || type == "cube" || type == "sphere" ||
           type == "disk"      || type == "cylinder";
}

inline OBJMesh makeBuiltinShape(const std::string& type, const PropertyList& props) {
    if (type == "rectangle") return makeRectangle();
    if (type == "cube")      return makeCube();
    if (type == "disk")      return makeDisk();
    if (type == "sphere")
        return makeSphere(props.getPoint("center", Point3f(0.f)), props.getFloat("radius", 1.f));
    return makeCylinder(props.getPoint("p0", Point3f(0.f, 0.f, 0.f)),
                        props.getPoint("p1", Point3f(0.f, 0.f, 1.f)),
                        props.getFloat("radius", 1.f));
}

/// Reverse the winding and the normals (Mitsuba's flip_normals)
inline void flipNormals(OBJMesh& m) {
    for (size_t i = 0; i + 2 < m.vertexIndex.size(); i += 3) {
        std::swap(m.vertexIndex[i + 1], m.vertexIndex[i + 2]);
        std::swap(m.normalIndex[i + 1], m.normalIndex[i + 2]);
        if (!m.texcoordIndex.empty())
            std::swap(m.texcoordIndex[i + 1], m.texcoordIndex[i + 2]);
    }
    for (Vector3f& n : m.normals)
        n = -n;
}

} // namespace futaba
