#pragma once
#include <iostream>
#include "engine/platform.hpp"
#include "renderer/renderer.hpp"
#include "engine/camera.hpp"
#include "engine/player.hpp"
#include "engine/input.hpp"
#include "engine/mapLoader.hpp"
#include "engine/collision.hpp"
#include "engine/raycast.hpp"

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
    
    Player m_play;

    MapLoader m_ml;
    Map m_map;

    CollisionWorld m_world;
    RayWorld m_rayWorld;

    GAME_STATE m_state = GAME_STATE::NONE;

    void pollEvents();
};
