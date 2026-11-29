#pragma once
#include <span>
#include "framebuffer.hpp"
#include "engine/core/mapLoader.hpp"
#include "engine/core/raycast.hpp"
#include "engine/world/lighting.hpp"

namespace DebugRenderer
{
    void traces(Framebuffer& buf, std::span<const DebugTrace> traces);
    void view2D(Framebuffer& buf, const Map& map);
    void flatColors(Framebuffer& buf, const Map& map, const DirectionalLight& light);
}
