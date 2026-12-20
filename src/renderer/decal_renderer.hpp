#pragma once
#include <span>
#include "framebuffer.hpp"
#include "engine/core/wall_decal.hpp"
#include "engine/core/mapLoader.hpp"
#include "engine/resource/resource_manager.hpp"
#include "engine/world/lighting.hpp"

namespace DecalRenderer
{
    void render(Framebuffer& buf, std::span<const Decal> decals, const Map& map, const ResourceManager& res, const DirectionalLight& light);
}
