#pragma once
#include <vector>
#include "engine/world/map.hpp"
#include "engine/world/lighting.hpp"

struct Vertex { float x, y, z, u, v, light; Uint32 tint = 0xFFFFFFFF; };

constexpr int TEX_WHITE = -1, TEX_FLOOR = -2, TEX_CEIL = -3;

struct Batch 
{
    int tex;
    Uint32 first, count;
};

struct MapMesh 
{
    std::vector<Vertex> vertices; std::vector<Batch> batches;
};

MapMesh  buildMapMesh(const Map& map, DirectionalLight light, int textureCount);
