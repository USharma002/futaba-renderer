#pragma once

#if __has_include(<cuda_runtime.h>)
    #include <cuda_runtime.h>
#endif
#include <algorithm>
#include <cmath>
#include <type_traits>

// Marks a function as callable from both CPU and GPU code. `inline` lets it be
// defined in a header that is included from several translation units; it does
// not force inlining (use __forceinline__ for that).
#ifdef __CUDACC__
    #define HD __host__ __device__ inline
#else
    #define HD inline
#endif

#ifdef __CUDA_ARCH__
    #define FAST_RSQRT(x)  rsqrtf(x)
    #define FAST_MAX(a, b) fmaxf(a, b)
    #define FAST_MIN(a, b) fminf(a, b)
#else
    #define FAST_RSQRT(x)  (1.0f / std::sqrt(x))
    #define FAST_MAX(a, b) std::max(a, b)
    #define FAST_MIN(a, b) std::min(a, b)
#endif

namespace futaba {

// -----------------------------------------------------------------------------
// Vectors and points
//
// Points and vectors are separate types so the compiler rejects meaningless
// operations: point - point = vector, point + vector = point, but point + point
// is only allowed for affine combinations such as barycentric interpolation.
// -----------------------------------------------------------------------------

template <typename T>
struct Vector2 {
    T x, y;

    HD Vector2() : x(0), y(0) {}
    HD Vector2(T x, T y) : x(x), y(y) {}
    HD explicit Vector2(T v) : x(v), y(v) {}

    // Component i: 0 = x, 1 = y.
    HD T  operator[](int i) const { return i == 0 ? x : y; }
    HD T& operator[](int i)       { return i == 0 ? x : y; }

    HD Vector2 operator+(const Vector2& v) const { return Vector2(x + v.x, y + v.y); }
    HD Vector2 operator-(const Vector2& v) const { return Vector2(x - v.x, y - v.y); }
    HD Vector2 operator*(T s) const { return Vector2(x * s, y * s); }
    HD Vector2 operator/(T s) const { return Vector2(x / s, y / s); }
    HD Vector2 operator-() const { return Vector2(-x, -y); }

    HD Vector2& operator+=(const Vector2& v) { x += v.x; y += v.y; return *this; }
    HD Vector2& operator*=(T s) { x *= s; y *= s; return *this; }

    HD T lengthSquared() const { return x * x + y * y; }
    HD T length() const { return std::sqrt(lengthSquared()); }
};

template <typename T>
struct Point2 {
    T x, y;

    HD Point2() : x(0), y(0) {}
    HD Point2(T x, T y) : x(x), y(y) {}
    HD explicit Point2(T v) : x(v), y(v) {}

    // Component i: 0 = x, 1 = y.
    HD T  operator[](int i) const { return i == 0 ? x : y; }
    HD T& operator[](int i)       { return i == 0 ? x : y; }

    HD Point2    operator+(const Vector2<T>& v) const { return Point2(x + v.x, y + v.y); }
    HD Point2     operator-(const Vector2<T>& v) const { return Point2(x - v.x, y - v.y); }
    HD Vector2<T> operator-(const Point2& p) const { return Vector2<T>(x - p.x, y - p.y); }
};

template <typename T>
struct Vector3 {
    T x, y, z;

    HD Vector3() : x(0), y(0), z(0) {}
    HD Vector3(T x, T y, T z) : x(x), y(y), z(z) {}
    HD Vector3(T v) : x(v), y(v), z(v) {}

    // Component i: 0 = x, 1 = y, 2 = z.
    HD T  operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
    HD T& operator[](int i)       { return i == 0 ? x : (i == 1 ? y : z); }

    HD Vector3 operator+(const Vector3& v) const { return Vector3(x + v.x, y + v.y, z + v.z); }
    HD Vector3 operator-(const Vector3& v) const { return Vector3(x - v.x, y - v.y, z - v.z); }
    HD Vector3 operator*(const Vector3& v) const { return Vector3(x * v.x, y * v.y, z * v.z); }
    HD Vector3 operator*(T s) const { return Vector3(x * s, y * s, z * s); }
    HD Vector3 operator-() const { return Vector3(-x, -y, -z); }

    HD Vector3 operator/(T s) const {
        if constexpr (std::is_floating_point_v<T>) {
            const T inv = T(1) / s;          // one division, three multiplications
            return Vector3(x * inv, y * inv, z * inv);
        } else {
            return Vector3(x / s, y / s, z / s);
        }
    }
    HD Vector3 operator/(const Vector3& v) const { return Vector3(x / v.x, y / v.y, z / v.z); }

    HD Vector3& operator+=(const Vector3& v) { x += v.x; y += v.y; z += v.z; return *this; }
    HD Vector3& operator*=(const Vector3& v) { x *= v.x; y *= v.y; z *= v.z; return *this; }
    HD Vector3& operator*=(T s) { x *= s; y *= s; z *= s; return *this; }

    HD T lengthSquared() const { return x * x + y * y + z * z; }
    HD T length() const { return std::sqrt(lengthSquared()); }
};

template <typename T>
struct Point3 {
    T x, y, z;

    HD Point3() : x(0), y(0), z(0) {}
    HD Point3(T x, T y, T z) : x(x), y(y), z(z) {}
    HD explicit Point3(T v) : x(v), y(v), z(v) {}

    // Component i: 0 = x, 1 = y, 2 = z.
    HD T  operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
    HD T& operator[](int i)       { return i == 0 ? x : (i == 1 ? y : z); }

    HD Point3    operator+(const Vector3<T>& v) const { return Point3(x + v.x, y + v.y, z + v.z); }
    HD Point3     operator-(const Vector3<T>& v) const { return Point3(x - v.x, y - v.y, z - v.z); }
    HD Vector3<T> operator-(const Point3& p) const { return Vector3<T>(x - p.x, y - p.y, z - p.z); }

    // Only meaningful for affine combinations (weights summing to 1).
    HD Point3 operator*(T s) const { return Point3(x * s, y * s, z * s); }
    HD Point3 operator+(const Point3& p) const { return Point3(x + p.x, y + p.y, z + p.z); }

    HD Point3 operator/(T s) const {
        if constexpr (std::is_floating_point_v<T>) {
            const T inv = T(1) / s;          // one division, three multiplications
            return Point3(x * inv, y * inv, z * inv);
        } else {
            return Point3(x / s, y / s, z / s);
        }
    }
};

using Vector2f = Vector2<float>;
using Vector2i = Vector2<int>;
using Point2f  = Point2<float>;
using Point2i  = Point2<int>;

using Vector3f = Vector3<float>;
using Vector3i = Vector3<int>;
using Point3f  = Point3<float>;
using Point3i  = Point3<int>;

// Linear RGB. The same C++ type as Vector3f, so the compiler cannot catch a
// colour being used as a direction or vice versa.
using Color3f  = Vector3<float>;

// Normals transform differently from vectors, but share the same storage.
using Normal3f = Vector3<float>;

// -----------------------------------------------------------------------------
// Vector functions
// -----------------------------------------------------------------------------

template <typename T>
HD T dot(const Vector3<T>& a, const Vector3<T>& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

template <typename T>
HD Vector3<T> cross(const Vector3<T>& a, const Vector3<T>& b) {
    return Vector3<T>(a.y * b.z - a.z * b.y,
                      a.z * b.x - a.x * b.z,
                      a.x * b.y - a.y * b.x);
}

// Returns v unchanged if it has zero length, instead of producing NaNs.
HD Vector3f normalize(const Vector3f& v) {
    const float len2 = v.x * v.x + v.y * v.y + v.z * v.z;
    if (len2 <= 0.0f)
        return v;
    const float inv = FAST_RSQRT(len2);
    return Vector3f(v.x * inv, v.y * inv, v.z * inv);
}

template <typename T> HD Vector3<T> operator*(T s, const Vector3<T>& v) { return v * s; }
template <typename T> HD Vector3<T> operator+(std::common_type_t<T> s, const Vector3<T>& v) { return v + Vector3<T>(s); }
template <typename T> HD Point3<T>  operator*(T s, const Point3<T>& p)  { return p * s; }

HD float clamp(float v, float lo, float hi) {
    return FAST_MAX(lo, FAST_MIN(hi, v));
}

HD float maxComponent(const Vector3f& v) {
    return FAST_MAX(v.x, FAST_MAX(v.y, v.z));
}

HD Vector3f lerp(const Vector3f& a, const Vector3f& b, float t) {
    return a * (1.0f - t) + b * t;
}

// -----------------------------------------------------------------------------
// 4x4 matrix, row-major: m[row][column]. Column 3 holds the translation.
// -----------------------------------------------------------------------------
struct Matrix4f {
    float m[4][4];

    // Identity.
    HD Matrix4f() {
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                m[i][j] = (i == j) ? 1.0f : 0.0f;
    }

    HD Matrix4f operator*(const Matrix4f& rhs) const {
        Matrix4f r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                r.m[i][j] = m[i][0] * rhs.m[0][j] + m[i][1] * rhs.m[1][j] +
                            m[i][2] * rhs.m[2][j] + m[i][3] * rhs.m[3][j];
        return r;
    }

    // Directions are not affected by translation.
    HD Vector3f operator*(const Vector3f& v) const {
        return Vector3f(m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
                        m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
                        m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z);
    }

    // Points are translated, and divided by w for projective matrices.
    HD Point3f operator*(const Point3f& p) const {
        const float x = m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3];
        const float y = m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3];
        const float z = m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3];
        const float w = m[3][0] * p.x + m[3][1] * p.y + m[3][2] * p.z + m[3][3];
        if (w == 1.0f || w == 0.0f)
            return Point3f(x, y, z);
        return Point3f(x / w, y / w, z / w);
    }

    static HD Matrix4f translate(const Vector3f& v) {
        Matrix4f r;
        r.m[0][3] = v.x;
        r.m[1][3] = v.y;
        r.m[2][3] = v.z;
        return r;
    }

    static HD Matrix4f scale(const Vector3f& v) {
        Matrix4f r;
        r.m[0][0] = v.x;
        r.m[1][1] = v.y;
        r.m[2][2] = v.z;
        return r;
    }

    // Rotation about `axis` by `angle` degrees (Rodrigues' formula).
    static HD Matrix4f rotate(const Vector3f& axis, float angle) {
        const float rad = angle * 3.14159265358979323846f / 180.0f;
        const float c = cosf(rad);
        const float s = sinf(rad);
        const Vector3f a = normalize(axis);

        Matrix4f r;
        r.m[0][0] = a.x * a.x + (1.0f - a.x * a.x) * c;
        r.m[0][1] = a.x * a.y * (1.0f - c) - a.z * s;
        r.m[0][2] = a.x * a.z * (1.0f - c) + a.y * s;

        r.m[1][0] = a.x * a.y * (1.0f - c) + a.z * s;
        r.m[1][1] = a.y * a.y + (1.0f - a.y * a.y) * c;
        r.m[1][2] = a.y * a.z * (1.0f - c) - a.x * s;

        r.m[2][0] = a.x * a.z * (1.0f - c) - a.y * s;
        r.m[2][1] = a.y * a.z * (1.0f - c) + a.x * s;
        r.m[2][2] = a.z * a.z + (1.0f - a.z * a.z) * c;
        return r;
    }

    static HD Matrix4f lookAt(const Point3f& origin, const Point3f& target, const Vector3f& up) {
        const Vector3f dir   = normalize(target - origin);
        const Vector3f left  = normalize(cross(normalize(up), dir));
        const Vector3f newUp = cross(dir, left);

        Matrix4f r;
        const Vector3f cols[4] = { left, newUp, dir, Vector3f(origin.x, origin.y, origin.z) };
        for (int j = 0; j < 4; ++j) {
            r.m[0][j] = cols[j].x;
            r.m[1][j] = cols[j].y;
            r.m[2][j] = cols[j].z;
        }
        return r;
    }

    HD Matrix4f transpose() const {
        Matrix4f r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                r.m[i][j] = m[j][i];
        return r;
    }

    HD float determinant() const {
        return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
             - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
             + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    }

    HD Matrix4f inverse() const {
        const float invDet = 1.0f / determinant();

        Matrix4f r;
        r.m[0][0] =  (m[1][1] * m[2][2] - m[1][2] * m[2][1]) * invDet;
        r.m[1][0] = -(m[1][0] * m[2][2] - m[1][2] * m[2][0]) * invDet;
        r.m[2][0] =  (m[1][0] * m[2][1] - m[1][1] * m[2][0]) * invDet;
        r.m[0][1] = -(m[0][1] * m[2][2] - m[0][2] * m[2][1]) * invDet;
        r.m[1][1] =  (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * invDet;
        r.m[2][1] = -(m[0][0] * m[2][1] - m[0][1] * m[2][0]) * invDet;
        r.m[0][2] =  (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * invDet;
        r.m[1][2] = -(m[0][0] * m[1][2] - m[0][2] * m[1][0]) * invDet;
        r.m[2][2] =  (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * invDet;

        const Vector3f t = r * Vector3f(m[0][3], m[1][3], m[2][3]);
        r.m[0][3] = -t.x;
        r.m[1][3] = -t.y;
        r.m[2][3] = -t.z;
        return r;
    }
};

} // namespace futaba
