#pragma once

#include "Mesh.h"

#include <charconv>
#include <cstdint>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace detail
{
// Parses one OBJ index ("5"), checks 1 <= index <= count, returns it 0-based.
inline std::optional<uint32_t> parseObjIndex(const std::string& text, std::size_t count)
{
    uint32_t index = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), index);
    if (error != std::errc{} || end != text.data() + text.size() || index < 1 || index > count)
    {
        return std::nullopt;
    }
    return index - 1;   // OBJ counts from 1
}
} // namespace detail

// Reads positions ("v"), texture coordinates ("vt") and faces ("f") from an OBJ file.
// Everything else (normals, groups, materials, ...) is skipped.
//
// OBJ indexes positions and UVs separately ("f 5/1 6/2 ..."), but a GPU index buffer has ONE
// index per vertex. So every unique (position, uv) pair becomes one Vertex in mesh.vertices.
// The cube: 8 positions, each used by 3 faces -> 20 unique (position, uv) pairs = 20 vertices.
//
// Faces with more than 3 corners are split into a fan of triangles (corner order kept).
// Returns nullopt if the file is missing or malformed.
inline std::optional<Mesh> loadObj(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        return std::nullopt;
    }

    std::vector<Vec3f> positions;
    std::vector<Vec2f> uvs;
    std::map<std::pair<uint32_t, uint32_t>, uint32_t> vertexOf;   // (position, uv) -> vertex index
    constexpr uint32_t kNoUv = UINT32_MAX;

    Mesh mesh;
    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream stream(line);
        std::string prefix;
        stream >> prefix;

        if (prefix == "v")
        {
            Vec3f p{};
            if (!(stream >> p.x >> p.y >> p.z))
            {
                return std::nullopt;
            }
            positions.push_back(p);
        }
        else if (prefix == "vt")
        {
            Vec2f uv{};
            if (!(stream >> uv.x >> uv.y))
            {
                return std::nullopt;
            }
            uvs.push_back(uv);
        }
        else if (prefix == "f")
        {
            // Each corner is "v", "v/vt", "v//vn" or "v/vt/vn".
            std::vector<uint32_t> corners;
            std::string word;
            while (stream >> word)
            {
                const std::size_t slash1 = word.find('/');
                const auto position = detail::parseObjIndex(word.substr(0, slash1), positions.size());
                if (!position)
                {
                    return std::nullopt;
                }

                uint32_t uvIndex = kNoUv;
                if (slash1 != std::string::npos)
                {
                    const std::size_t slash2 = word.find('/', slash1 + 1);
                    const std::string uvText = word.substr(slash1 + 1, slash2 - slash1 - 1);
                    if (!uvText.empty())   // "v//vn" has no uv
                    {
                        const auto uv = detail::parseObjIndex(uvText, uvs.size());
                        if (!uv)
                        {
                            return std::nullopt;
                        }
                        uvIndex = *uv;
                    }
                }

                // Reuse the vertex if this (position, uv) pair was seen before.
                const auto key = std::make_pair(*position, uvIndex);
                auto it = vertexOf.find(key);
                if (it == vertexOf.end())
                {
                    Vertex vertex{};
                    vertex.position = positions[*position];
                    if (uvIndex != kNoUv)
                    {
                        vertex.uv = uvs[uvIndex];
                    }
                    mesh.vertices.push_back(vertex);
                    it = vertexOf.emplace(key, static_cast<uint32_t>(mesh.vertices.size() - 1)).first;
                }
                corners.push_back(it->second);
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
