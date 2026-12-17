#pragma once
#include <iostream>
#include "engine/core/platform.hpp"
#include "renderer/renderer.hpp"
#include "engine/world/camera.hpp"
#include "engine/world/player.hpp"
#include "engine/core/input.hpp"
#include "engine/core/mapLoader.hpp"
#include "engine/core/collision.hpp"
#include "engine/core/raycast.hpp"
#include "engine/world/entity_manager.hpp"
#include "engine/world/world.hpp"

#include "actors/actor_jim.hpp"

#include "engine/bsp/bsp_build.hpp"

#include "globals/build_info.hpp"

enum class GAME_STATE
{
    NONE,
    DEBUG,
    PLAY,
    PLAY_DEBUG
};

class Game
{
public:
    Game() {}

    bool init();
    void run();
    void end();

private:
    SDL_Window* m_win = nullptr;
    SDL_Renderer* m_sdlren = nullptr;

    Renderer m_ren;

    SDL_Event event;
    bool m_running = true;

    Uint64 lastTime = 0;
    float delta = 0.0f; 

    ResourceManager m_resource;
    EntityManager m_entities;

    DebugTraceBuffer m_debugTraces;
    
    Player m_play;

    MapLoader m_ml;
    Map m_map;

    WorldContext m_worldCtx;
    CollisionWorld m_world;
    RayWorld m_rayWorld;

    GAME_STATE m_state = GAME_STATE::NONE;

    void pollEvents();
};
