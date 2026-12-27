#pragma once
#include "Geometry.h"
#include <array>
#include <cmath>
#include <cstdint>

// Result of clipping one triangle against the near plane.
// Clipping a triangle against one plane leaves at most 4 corners, so a fixed array is enough
// (hardware uses a fixed-size buffer too; no heap allocation per triangle).
//   count == 0 : triangle fully behind the near plane, draw nothing
//   count == 3 : one triangle  (v[0], v[1], v[2])
//   count == 4 : two triangles (v[0], v[1], v[2]) and (v[0], v[2], v[3])
// The corners are in the same order as the input, so the winding is kept.
struct ClipResult
{
    std::array<Vec4f, 4> v{};
    std::array<Vec2f, 4> uv{};
    uint32_t count{0};
};


struct VertexShaderOutput
{
    Vec4f position{};  //gl_Position, Clip Space
    Vec2f uv{};

};

// Clips the triangle (a, b, c), given in clip space (after P * V * M, before the divide),
// against the near plane z = -w. Every output vertex has z + w >= 0, so w >= near > 0.
inline ClipResult clipNear(const VertexShaderOutput& a, const VertexShaderOutput& b, const VertexShaderOutput& c)
{
    ClipResult result{};

    const std::array<VertexShaderOutput, 3> vertices{a, b, c};

    
    std::array<std::float_t, 3> distances{};
    distances[0] = a.position.z + a.position.w;
    distances[1] = b.position.z + b.position.w;
    distances[2] = c.position.z + c.position.w;

    for (uint32_t idx{0}; idx < 3u; ++idx) 
    {
        const VertexShaderOutput& P = vertices[idx];
        const VertexShaderOutput& Q = vertices[(idx + 1u) % 3u];
        const std::float_t dP = distances[idx];
        const std::float_t dQ = distances[(idx + 1u) % 3u];

        // This vertex is inside the near plane: keep it.
        if (dP >= 0.0F)
        {
            result.v[result.count] = P.position;
            result.uv[result.count++] = P.uv;
        }

        // This vertex is inside and next is outside, or vice versa: that's why edge crosses the near plane.
        // Add the intersection point.
        if ((dP >= 0.0F) != (dQ >= 0.0F))
        {
            const std::float_t t = dQ / (dQ - dP);
            result.v[result.count] = lerp(Q.position, P.position, t);
            result.uv[result.count++] = lerp(Q.uv, P.uv, t);
        }
    
    }
    return result;



    /*
    const std::float_t d0 = distances[0];
    const std::float_t d1 = distances[1];
    const std::float_t d2 = distances[2];

    // all vertices are inside the near plane
    if(d0 >= 0.0F && d1 >= 0.0F && d2 >= 0.0F)
    {
        result.v[0] = a;
        result.v[1] = b;
        result.v[2] = c;
        result.count = 3;
        return result;
    }

    // All vertices are outside the near plane
    if (d0 < 0.0f && d1 < 0.0f && d2 < 0.0f)
    {
        return result; // count is 0
    }

    // 2 Vertices outside and 1 vertex inside
    if ((d0 < 0.0F && d1 < 0.0F && d2 >= 0.0F) || (d0 < 0.0F && d2 < 0.0F && d1 >= 0.0F) || (d1 < 0.0F && d2 < 0.0F && d0 >= 0.0F)) 
    {
        
        if(d0 < 0.0F && d1 < 0.0F && d2 >= 0.0F)
        {
            const Vec4f newVertex0 = a + (b - a) * (d0 / (d0 - d1));
            const Vec4f newVertex1 = a + (c - a) * (d0 / (d0 - d2));

            result.v[0] = newVertex0;
            result.v[1] = newVertex1;
            result.v[2] = c;
            result.count = 3;
        }
        else if (d0 < 0.0F && d2 < 0.0F && d1 >= 0.0F) {
            const Vec4f newVertex0 = b + (a - b) * (d1 / (d1 - d0));
            const Vec4f newVertex1 = b + (c - b) * (d1 / (d1 - d2));

            result.v[0] = newVertex0;
            result.v[1] = newVertex1;
            result.v[2] = c;
            result.count = 3;
        }
        else if (d1 < 0.0F && d2 < 0.0F && d0 >= 0.0F) {
            const Vec4f newVertex0 = c + (a - c) * (d2 / (d2 - d0));
            const Vec4f newVertex1 = c + (b - c) * (d2 / (d2 - d1));

            result.v[0] = newVertex0;
            result.v[1] = newVertex1;
            result.v[2] = a;
            result.count = 3;
        }        
    }

    // 1 vertex outside and 2 vertices inside
    if ((d0 < 0.0F && d1 >= 0.0F && d2 >= 0.0F) || (d1 < 0.0F && d0 >= 0.0F && d2 >= 0.0F) || (d2 < 0.0F && d0 >= 0.0F && d1 >= 0.0F)) 
    {
        if (d0 < 0.0F && d1 >= 0.0F && d2 >= 0.0F) {
            const Vec4f newVertex0 = a + (b - a) * (d0 / (d0 - d1));
            const Vec4f newVertex1 = a + (c - a) * (d0 / (d0 - d2));

            result.v[0] = b;
            result.v[1] = c;
            result.v[2] = newVertex1;
            result.v[3] = newVertex0;
            result.count = 4;
        }
        else if (d1 < 0.0F && d0 >= 0.0F && d2 >= 0.0F) {
            const Vec4f newVertex0 = b + (a - b) * (d1 / (d1 - d0));
            const Vec4f newVertex1 = b + (c - b) * (d1 / (d1 - d2));

            result.v[0] = a;
            result.v[1] = c;
            result.v[2] = newVertex1;
            result.v[3] = newVertex0;
            result.count = 4;
        }
        else if (d2 < 0.0F && d0 >= 0.0F && d1 >= 0.0F) {
            const Vec4f newVertex0 = c + (a - c) * (d2 / (d2 - d0));
            const Vec4f newVertex1 = c + (b - c) * (d2 / (d2 - d1));

            result.v[0] = a;
            result.v[1] = b;
            result.v[2] = newVertex1;
            result.v[3] = newVertex0;
            result.count = 4;
        }
    }

    return result;
    */
}
