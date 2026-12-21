#pragma once
#include <vector>
#include "framebuffer.hpp"
#include "engine/core/wall_decal.hpp"
#include "engine/core/mapLoader.hpp"
#include "engine/resource/resource_manager.hpp"
#include "engine/world/lighting.hpp"

namespace DecalRenderer
{
    void render(Framebuffer& buf, const std::vector<Decal>& decals, const Map& map, const ResourceManager& res, const DirectionalLight& light);
}
