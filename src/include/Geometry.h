#pragma once
#include <cmath>
#include <concepts>
#include <cstdint>


struct Vec2i
{
    int32_t x;
    int32_t y;
};

struct Vec3i
{
    int32_t x;
    int32_t y;
    int32_t z;
};



struct Vec2f
{
    std::float_t x;
    std::float_t y;
};

struct Vec3f
{
    std::float_t x;
    std::float_t y;
    std::float_t z;
};

struct Vec4f
{
    std::float_t x;
    std::float_t y;
    std::float_t z;
    std::float_t w;

    Vec4f()
        : x(0.0f), y(0.0f), z(0.0f), w(0.0f)
    {
    }
    Vec4f(const Vec3f& v, std::float_t w)
        : x(v.x), y(v.y), z(v.z), w(w)
    {
    }
    Vec4f(std::float_t x, std::float_t y, std::float_t z, std::float_t w)
        : x(x), y(y), z(z), w(w)
    {
    }

    Vec4f operator-(const Vec4f& other) const
    {
        return {x - other.x, y - other.y, z - other.z, w - other.w};
    }

    Vec4f operator+(const Vec4f& other) const
    {
        return {x + other.x, y + other.y, z + other.z, w + other.w};
    }

    Vec4f operator*(std::float_t scalar) const
    {
        return {x * scalar, y * scalar, z * scalar, w * scalar};
    }
};



struct Mat4f
{
    std::float_t m[4][4];

    static Mat4f identity()
    {
        return {{
            {1.0f, 0.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 1.0f, 0.0f},
            {0.0f, 0.0f, 0.0f, 1.0f}
        }};
    }

    static Mat4f translate(const Vec3f& offset)
    {
        Mat4f result = identity();
        result.m[0][3] = offset.x;
        result.m[1][3] = offset.y;
        result.m[2][3] = offset.z;
        return result;
    }

    // DOn't give axis with zero length.
    static Mat4f rotate(const Vec3f& axis, std::float_t angle)
    {
        const std::float_t length = std::sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
        const std::float_t x = axis.x / length;
        const std::float_t y = axis.y / length;
        const std::float_t z = axis.z / length;
        const std::float_t c = std::cos(angle);
        const std::float_t s = std::sin(angle);
        const std::float_t t = 1.0f - c;

        return {{
            {t * x * x + c,     t * x * y - s * z, t * x * z + s * y, 0.0f},
            {t * x * y + s * z, t * y * y + c,     t * y * z - s * x, 0.0f},
            {t * x * z - s * y, t * y * z + s * x, t * z * z + c,     0.0f},
            {0.0f,               0.0f,               0.0f,               1.0f}
        }};
    }

    static Mat4f scale(const Vec3f& factors)
    {
        return {{
            {factors.x, 0.0f, 0.0f, 0.0f},
            {0.0f, factors.y, 0.0f, 0.0f},
            {0.0f, 0.0f, factors.z, 0.0f},
            {0.0f, 0.0f, 0.0f, 1.0f}
        }};
    }

    static Mat4f perspective(std::float_t fovY, std::float_t aspect, std::float_t nearPlane, std::float_t farPlane)
    {
        const std::float_t f = 1.0f / std::tan(fovY * 0.5f);
        return {{
            {f / aspect, 0.0f, 0.0f, 0.0f},
            {0.0f, f, 0.0f, 0.0f},
            {0.0f, 0.0f, (farPlane + nearPlane) / (nearPlane - farPlane), (2.0f * farPlane * nearPlane) / (nearPlane - farPlane)},
            {0.0f, 0.0f, -1.0f, 0.0f}
        }};
    }

    Vec4f operator*(const Vec4f& v) const
    {
        return {
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
            m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w
        };
    }

    Mat4f operator*(const Mat4f& other) const
    {
        Mat4f result{};
        for (int32_t row = 0; row < 4; ++row)
        {
            for (int32_t col = 0; col < 4; ++col)
            {
                for (int32_t k = 0; k < 4; ++k)
                {
                    result.m[row][col] += m[row][k] * other.m[k][col];
                }
            }
        }
        return result;
    }


};



// lerp support for Vec2f and Vec3f 
// Component-wise addition, subtraction and scalar multiplication.
inline Vec2f operator+(const Vec2f& a, const Vec2f& b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2f operator-(const Vec2f& a, const Vec2f& b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2f operator*(const Vec2f& a, std::float_t s) { return {a.x * s, a.y * s}; }

inline Vec3f operator+(const Vec3f& a, const Vec3f& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3f operator-(const Vec3f& a, const Vec3f& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3f operator*(const Vec3f& a, std::float_t s) { return {a.x * s, a.y * s, a.z * s}; }

// Linear interpolation: t = 0 gives p, t = 1 gives q.
// Works for any type with a + b, a - b and a * float: float, Vec2f, Vec3f, Vec4f.
template <typename T>
    requires requires(T a, std::float_t s) { { a + a } -> std::convertible_to<T>;
                                             { a - a } -> std::convertible_to<T>;
                                             { a * s } -> std::convertible_to<T>; }
inline T lerp(const T& p, const T& q, std::float_t t)
{
    return p + (q - p) * t;
}
