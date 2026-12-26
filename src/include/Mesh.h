#pragma once
#include "Geometry.h"
#include <vector>



struct Vertex
{
    Vec3f position;
};

struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};