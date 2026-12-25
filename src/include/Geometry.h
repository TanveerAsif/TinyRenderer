#pragma once
#include <cmath>

struct Vec2
{
    std::float_t x;
    std::float_t y;
};


inline std::float_t edgeFunction(const Vec2& v1, const Vec2& v2, const Vec2& p)
{
    // Find Eq of line passing from two points(x1, y1) and (x2, y2) =>  E : (y - y1) = m * (x - x1)
    // m = (y2 - y1) / (x2 - x1)
    // Rearranging gives E = (y - y1) * (x2 - x1) -  (y2 - y1) * (x - x1)


    // If lines pass from p
    // E = (p.y - y1) * (x2 - x1) - (y2 - y1) * (p.x - x1)
    // E = (p.y - v1.y) * (v2.x - v1.x) - (v2.y - v1.y) * (p.x - v1.x)

    return (p.y - v1.y) * (v2.x - v1.x) - (v2.y - v1.y) * (p.x - v1.x);
}