#pragma once
#include "framebuffer.hpp"
#include "rasterizer.hpp"

#include "engine/resource/resource_manager.hpp"
#include "engine/world/map.hpp"
#include "engine/world/lighting.hpp"
#include "bsp/bsp_traverse.hpp"

class WorldRenderer
{
public:
    void render(Framebuffer& buf, const Map& map, const ResourceManager& res, const DirectionalLight& light);

private:
    int  findCameraSector(const Map& map, Vector2 p);
    void drawWalls(Framebuffer& buf, const Map& map, const ResourceManager& res, const DirectionalLight& light, Vector2 camPos, int camSector);
    void drawFlats(Framebuffer& buf, const Map& map, const ResourceManager& res, int camSector);

    int  m_lastCamSector = -1;
    std::vector<Wall> m_order;       
    std::vector<uint32_t> m_light256; 
};
