#pragma once
#include <iostream>
#include <vector>
#include <memory>
#include <cstring>
#include <SDL3/SDL.h>

#include "framebuffer.hpp"
#include "rasterizer.hpp"
#include "debug_view.hpp"
#include "world_renderer.hpp"

#include "engine/resource/resource_manager.hpp"
#include "engine/world/lighting.hpp"
#include "engine/core/raycast.hpp"
#include "engine/core/sprite3D.hpp"

class Renderer
{
public:
    Renderer() {}
    explicit Renderer(SDL_Renderer* ren) : m_ren(ren) { m_buf.create(ren); }

    void setLight(const DirectionalLight& l) { m_light = l; m_light.dir = m_light.dir.normalized(); }
    Framebuffer* getBuf() { return &m_buf; }

    void begin() { m_buf.clear(rgb(0, 0, 0)); }
    void renderScene(const Map& map, const ResourceManager& res, const std::vector<Sprite3D>& sprites , std::span<const DebugTrace> traces = {})
    {
        m_world.render(m_buf, map, res, m_light);
        renderSprites(&m_buf, res, sprites, map);
        if constexpr (IS_DEBUG) DebugRenderer::traces(m_buf, traces);
    }
    void end() { m_buf.present(m_ren); }

private:
    SDL_Renderer* m_ren;
    Framebuffer m_buf;
    DirectionalLight m_light;
    WorldRenderer m_world;
};
