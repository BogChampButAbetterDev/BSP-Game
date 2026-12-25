#pragma once
#include <vector>
#include "engine/world/map.hpp"
#include "engine/world/lighting.hpp"

struct Vertex { float x, y, z, r, g, b; };

std::vector<Vertex> buildMapMesh(const Map& map, DirectionalLight light);
