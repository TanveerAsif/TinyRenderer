#pragma once

#include "Mesh.h"

#include <charconv>
#include <cstdint>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

// Reads positions ("v") and faces ("f") from an OBJ file. Everything else is skipped.
// Faces with more than 3 corners are split into triangles.
// Returns nullopt if the file is missing or malformed.
inline std::optional<Mesh> loadObj(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        return std::nullopt;
    }

    Mesh mesh;
    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream stream(line);
        std::string prefix;
        stream >> prefix;

        if (prefix == "v")
        {
            Vertex vertex;
            if (!(stream >> vertex.position.x >> vertex.position.y >> vertex.position.z))
            {
                return std::nullopt;
            }
            mesh.vertices.push_back(vertex);
        }

        else if (prefix == "f")
        {
            // Each corner is "v", "v/vt", "v//vn" or "v/vt/vn": keep only v (before the first '/').
            std::vector<uint32_t> corners;
            std::string word;
            while (stream >> word)
            {
                const std::string head = word.substr(0, word.find('/'));
                uint32_t index = 0;
                const auto [end, error] = std::from_chars(head.data(), head.data() + head.size(), index);
                if (error != std::errc{} || index < 1 || index > mesh.vertices.size())
                {
                    return std::nullopt;   // not a number, or outside the v lines read so far
                }
                corners.push_back(index - 1);   // OBJ counts from 1
            }
            if (corners.size() < 3)
            {
                return std::nullopt;
            }

            // Fan split: (c0, c1, c2), (c0, c2, c3), ... keeps the corner order, so the winding is kept.
            for (std::size_t k = 1; k + 1 < corners.size(); ++k)
            {
                mesh.indices.push_back(corners[0]);
                mesh.indices.push_back(corners[k]);
                mesh.indices.push_back(corners[k + 1]);
            }
        }
    }

    return mesh;
}