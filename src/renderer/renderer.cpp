#include "renderer.hpp"

void Renderer::renderWorld(const Map &map, const ResourceManager &res)
{
    m_world.render(m_buf, map, res, m_light);
}

void Renderer::renderAllSprites(const Map &map, const ResourceManager &res, const std::vector<Sprite3D> &sprites)
{
    renderSprites(&m_buf, res, sprites, map);
}
